#include "astra/string_pool.hpp"
#include <stdexcept>

namespace astra
{
    StringId StringPool::intern(std::string_view text)
    {
        if (auto it = lookup_.find(text); it != lookup_.end())
        {
            return it->second;
        }
    }
}