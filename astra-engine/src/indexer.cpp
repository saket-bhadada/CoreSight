#include "astra/indexer.hpp"

#include <tree_sitter/api.h>

#include <cstring>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

extern "C"
{
    const TSLanguage *tree_sitter_python();
    const TSLanguage *tree_sitter_cpp();
}

namespace astra
{
    namespace
    {
        enum class SourceLang
        {
            python,
            Cpp
        };

        struct TSParserDeleter
        {
            void operator()(TSParser *p) const noexcept
            {
                if (p)
                    ts_parser_delete(p);
            }
        };
        struct TSTreeDeleter
        {
            void operator()(TSTree *t) const noexcept
            {
                if (p)
                    ts_tree_delete(p);
            }
        };
    }
} // namespace  astra