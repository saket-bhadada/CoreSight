#include "astra/graph.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <ostream>
#include <unordered_set>

namespace astra
{

    namespace
    {

        std::string to_lower_ascii(std::string_view sv)
        {
            std::string out;
            out.reserve(sv.size());
            for (unsigned char c : sv)
            {
                out.push_back(static_cast<char>(std::tolower(c)));
            }
            return out;
        }

        uint64_t pack_edge_key(NodeId src, NodeId dst, EdgeKind kind) noexcept
        {
            return (static_cast<uint64_t>(src) << 33) |
                   (static_cast<uint64_t>(dst) << 1) |
                   static_cast<uint64_t>(kind == EdgeKind::Contains ? 1 : 0);
        }

    } // namespace

    const char *to_string(NodeKind kind) noexcept
    {
        switch (kind)
        {
        case NodeKind::Function:
            return "function";
        case NodeKind::Method:
            return "method";
        case NodeKind::Class:
            return "class";
        case NodeKind::Struct:
            return "struct";
        }
        return "unknown";
    }

    const char *to_string(EdgeKind kind) noexcept
    {
        switch (kind)
        {
        case EdgeKind::Calls:
            return "CALLS";
        case EdgeKind::Contains:
            return "CONTAINS";
        }
        return "UNKNOWN";
    }

    std::string escape_json(std::string_view input)
    {
        std::string out;
        out.reserve(input.size() + 16);
        for (unsigned char c : input)
        {
            switch (c)
            {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\b':
                out += "\\b";
                break;
            case '\f':
                out += "\\f";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (c < 0x20)
                {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(c));
                    out += buf;
                }
                else
                {
                    out.push_back(static_cast<char>(c));
                }
                break;
            }
        }
        return out;
    }

    NodeId CodeGraph::add_node(
        NodeKind kind,
        std::string_view file_path,
        std::string_view name,
        uint32_t start_line,
        uint32_t end_line,
        uint32_t start_byte,
        uint32_t end_byte)
    {
        const auto id = static_cast<NodeId>(nodes_.size());
        const StringId file_id = pool_.intern(file_path);
        const StringId name_id = pool_.intern(name);

        nodes_.push_back(Node{
            id, kind, file_id, name_id, start_line, end_line, start_byte, end_byte});
        outgoing_.emplace_back();
        incoming_.emplace_back();
        name_index_[name_id].push_back(id);

        return id;
    }

    void CodeGraph::add_edge(NodeId source, NodeId target, EdgeKind kind)
    {
        if (source >= nodes_.size() || target >= nodes_.size() || source == target)
        {
            return;
        }
        const Edge e{source, target, kind};
        outgoing_[source].push_back(e);
        incoming_[target].push_back(e);
        edge_count_++;
    }

    void CodeGraph::add_pending_call(NodeId caller_id, std::string_view callee_name)
    {
        if (callee_name.empty() || caller_id >= nodes_.size())
        {
            return;
        }
        pending_calls_.push_back(PendingCall{caller_id, pool_.intern(callee_name)});
    }

    size_t CodeGraph::resolve_pending_calls()
    {
        std::unordered_set<uint64_t> seen_edges;
        seen_edges.reserve(pending_calls_.size() + edge_count_);

        for (const auto &edges : outgoing_)
        {
            for (const auto &e : edges)
            {
                seen_edges.insert(pack_edge_key(e.source, e.target, e.kind));
            }
        }

        size_t resolved = 0;
        constexpr size_t MAX_AMBIGUOUS_TARGETS = 4;

        for (const auto &call : pending_calls_)
        {
            auto it = name_index_.find(call.callee_name);
            if (it == name_index_.end())
            {
                continue;
            }

            const auto &candidates = it->second;
            const StringId caller_file = nodes_[call.caller_id].file_path;

            // Prefer targets defined in the same file first
            std::vector<NodeId> same_file_targets;
            for (NodeId cand : candidates)
            {
                if (cand != call.caller_id && nodes_[cand].file_path == caller_file)
                {
                    same_file_targets.push_back(cand);
                }
            }

            const auto &targets = !same_file_targets.empty() ? same_file_targets : candidates;
            if (targets.size() > MAX_AMBIGUOUS_TARGETS)
            {
                continue; // Skip overly generic names (e.g., "get", "size") to avoid noise
            }

            for (NodeId target_id : targets)
            {
                if (target_id == call.caller_id)
                    continue;
                const uint64_t key = pack_edge_key(call.caller_id, target_id, EdgeKind::Calls);
                if (seen_edges.insert(key).second)
                {
                    add_edge(call.caller_id, target_id, EdgeKind::Calls);
                    resolved++;
                }
            }
        }

        pending_calls_.clear();
        pending_calls_.shrink_to_fit();
        return resolved;
    }

    const Node &CodeGraph::node(NodeId id) const
    {
        return nodes_.at(id);
    }

    const std::vector<Edge> &CodeGraph::outgoing(NodeId id) const
    {
        return outgoing_.at(id);
    }

    const std::vector<Edge> &CodeGraph::incoming(NodeId id) const
    {
        return incoming_.at(id);
    }

    std::vector<NodeId> CodeGraph::find_exact(std::string_view symbol_name) const
    {
        const StringId sid = pool_.find(symbol_name);
        if (sid == INVALID_STRING_ID)
            return {};
        if (auto it = name_index_.find(sid); it != name_index_.end())
        {
            return it->second;
        }
        return {};
    }

    std::vector<NodeId> CodeGraph::find_matching(std::string_view query, size_t limit) const
    {
        if (query.empty() || limit == 0)
            return {};

        // 1. Exact matches first
        std::vector<NodeId> results = find_exact(query);
        if (results.size() >= limit)
        {
            results.resize(limit);
            return results;
        }

        std::unordered_set<NodeId> seen(results.begin(), results.end());
        const std::string lower_query = to_lower_ascii(query);

        // 2. Case-insensitive substring match against symbol names and file paths
        for (const auto &n : nodes_)
        {
            if (seen.contains(n.id))
                continue;

            const std::string lower_name = to_lower_ascii(pool_.get(n.name));
            const std::string lower_file = to_lower_ascii(pool_.get(n.file_path));

            if (lower_name.find(lower_query) != std::string::npos ||
                lower_file.find(lower_query) != std::string::npos)
            {
                results.push_back(n.id);
                seen.insert(n.id);
                if (results.size() >= limit)
                    break;
            }
        }
        return results;
    }

    std::string CodeGraph::read_snippet(NodeId id) const
    {
        const Node &n = nodes_.at(id);
        if (n.end_byte <= n.start_byte)
            return {};

        const std::string path_str(pool_.get(n.file_path));
        std::ifstream file(path_str, std::ios::in | std::ios::binary);
        if (!file.is_open())
            return {};

        const size_t length = static_cast<size_t>(n.end_byte - n.start_byte);
        file.seekg(static_cast<std::streamoff>(n.start_byte), std::ios::beg);
        if (!file.good())
            return {};

        std::string snippet(length, '\0');
        file.read(snippet.data(), static_cast<std::streamsize>(length));
        snippet.resize(static_cast<size_t>(file.gcount()));
        return snippet;
    }

    void CodeGraph::export_json(std::ostream &out, bool include_snippets) const
    {
        out << "{\n  \"nodes\": [\n";
        for (size_t i = 0; i < nodes_.size(); ++i)
        {
            const Node &n = nodes_[i];
            out << "    {\"id\": " << n.id
                << ", \"kind\": \"" << to_string(n.kind) << "\""
                << ", \"name\": \"" << escape_json(pool_.get(n.name)) << "\""
                << ", \"file\": \"" << escape_json(pool_.get(n.file_path)) << "\""
                << ", \"start_line\": " << n.start_line
                << ", \"end_line\": " << n.end_line;
            if (include_snippets)
            {
                out << ", \"code_snippet\": \"" << escape_json(read_snippet(n.id)) << "\"";
            }
            out << "}" << (i + 1 < nodes_.size() ? ",\n" : "\n");
        }
        out << "  ],\n  \"edges\": [\n";

        bool first_edge = true;
        for (const auto &edges : outgoing_)
        {
            for (const auto &e : edges)
            {
                if (!first_edge)
                    out << ",\n";
                first_edge = false;
                out << "    {\"source\": " << e.source
                    << ", \"target\": " << e.target
                    << ", \"kind\": \"" << to_string(e.kind) << "\"}";
            }
        }
        out << "\n  ]\n}\n";
    }

} // namespace astra