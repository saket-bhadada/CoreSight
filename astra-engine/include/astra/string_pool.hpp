#pragma once

#include <iostream>
#include <string>
#include <deque>
#include <unordered_map>

namespace astra
{
    using StringId = uint32_t;
    inline constexpr StringId INVALID_STRING_ID = std::numeric_limits<uint32_t>::max();

    class StringPool
    {
    public:
        StringPool() = default;
        StringPool(const StringPool &) = delete;
        StringPool &operator=(const StringPool &) = delete;
        StringPool(StringPool &&) = delete;
        StringPool &operator=(StringPool &&) = delete;
        StringId intern(std::string_view text);
        StringId find(std::string_view text) const;
        std::string_view get(StringId id) const;
        size_t size() const noexcept;

    private:
        std::deque<std::string> storage_;
        std::unordered_map<std::string_view, StringId> lookup_;
    };
}