#pragma once
#include "astra/string_pool.hpp"
#include <vector>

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
    };

}