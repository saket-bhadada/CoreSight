#pragma once
#include "astra/graph.hpp"
#include <cstddef>
#include <string>
#include <vector>

namespace astra
{
    struct RetrievalConfig
    {
        int max_hoop = 2;
        size_t max_token_budget = 6000;
        size_t max_seed = 5;
    };

    struct RankedNode
    {
        NodeId id;
        int hop_distance;
        size_t degree;
        double score;
        size_t estimated_token;
        std::string code_snippet;
    };

    struct SubgraphResult
    {
        size_t estimated_token = 0;
        std::vector<RankedNode> nodes;
        std::vector<Edge> edges;
        std::string to_json(const CodeGraph &graph) const;
    };

    class GraphTraversal
    {
    public:
        explicit GraphTraversal(const CodeGraph &graph);
        SubgraphResult retrieve_from_seeds(const std::vector<NodeId> &seed_nodes, const RetrievalConfig &config = {}) const;
        SubgraphResult retrieve_by_query(std::string_view query, const RetrievalConfig &config = {}) const;

    private:
        const CodeGraph &graph_;
    };
}