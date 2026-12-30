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
        const auto id = static_cast<StringId>(storage_.size());
        const std::string &stored = storage_.emplace_back(text);
        lookup_.emplace(std::string_view(stored), id);
        return id;
    }

    StringId StringPool::find(std::string_view text) const
    {
        if (auto it = lookup_.find(text); it != lookup_.end())
        {
            return it->second;
        }
        return INVALID_STRING_ID;
    }

    std::string_view StringPool::get(StringId id) const
    {
        if (id >= storage_.size())
        {
            throw std::out_of_range("StringPool::get: invalid StringId");
        }
        return storage_[id];
    }

    size_t StringPool::size() const noexcept
    {
        return storage_.size();
    }
}