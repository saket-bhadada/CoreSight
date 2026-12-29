#pragma once

#include "astra/graph.hpp"

#include <cstddef>
#include <filesystem>

namespace astra
{
    struct IndexStats
    {
        size_t files_scanned = 0;
        size_t files_parsed = 0;
        size_t file_failed = 0;
        size_t nodes_created = 0;
        size_t edges_resolved = 0;
    };

    class RepositoryIndexer
    {
    public:
        explicit RepositoryIndexer(CodeGraph &graph);

        IndexStats index_repository(const std::filesystem::path &repo_root);
        bool index_file(const std::filesystem::path &file_path);

    private:
        CodeGraph &graph_;
    };
}