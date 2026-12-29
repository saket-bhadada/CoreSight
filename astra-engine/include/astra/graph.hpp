#pragma once
#include "astra/string_pool.hpp"
#include <vector>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>
#include <unordered_map>
// #include <vector>

namespace astra
{
    using NodeId = uint32_t;

    enum class NodeKind : uint8_t
    {
        Function,
        Method,
        Class,
        Struct
    };
    enum class EdgeKind : uint8_t
    {
        Calls,
        Contains
    };
    const char *to_string(NodeKind kind) noexcept;
    const char *to_string(EdgeKind kind) noexcept;

    struct Node
    {
        NodeId id;
        NodeKind kind;
        StringId name;
        StringId file_path;
        uint32_t start_line;
        uint32_t end_line;
        uint32_t start_byte;
        uint32_t end_byte;
    };

    struct Edge
    {
        NodeId source;
        NodeId target;
        EdgeKind kind;
    };

    struct PendingCall
    {
        NodeId caller_id;
        StringId callee_name;
    };

    class CodeGraph
    {
    public:
        CodeGraph() = default;
        CodeGraph(const CodeGraph &) = delete;
        CodeGraph &operator=(const CodeGraph &) = delete;
        CodeGraph(CodeGraph &&) = delete;
        CodeGraph &operator=(CodeGraph &&) = delete;

        NodeId add_node(
            NodeKind kind,
            std::string_view file_path,
            std::string_view name,
            uint32_t start_line,
            uint32_t end_line,
            uint32_t start_byte,
            uint32_t end_byte);

        void add_edge(NodeId source, NodeId target, EdgeKind kind);
        void add_pending_call(NodeId caller_id, std::string_view callee_name);
        size_t resolve_pending_calls();

        const Node &node(NodeId id) const;
        const std::vector<Edge> &outgoing(NodeId id) const;
        const std::vector<Edge> &incoming(NodeId id) const;

        std::vector<NodeId> find_exact(std::string_view symbol_name) const;
        std::vector<NodeId> find_matching(std::string_view query, size_t limit = 5) const;

        const StringPool &pool() const noexcept { return pool_; }
        size_t node_count() const noexcept { return nodes_.size(); }
        size_t edge_count() const noexcept { return edge_count_; }

        std::string read_snippet(NodeId id) const;

        void export_json(std::ostream &out, bool include_snippets = false) const;

    private:
        StringPool pool_;
        std::vector<Node> nodes_;
        std::vector<std::vector<Edge>> outgoing_;
        std::vector<std::vector<Edge>> incoming_;
        std::unordered_map<NodeId, std::vector<NodeId>> name_index_;
        std::vector<PendingCall> pending_calls_;
        size_t edge_count_ = 0;
    };
    std::string_view escape_json(std::string_view input);
}