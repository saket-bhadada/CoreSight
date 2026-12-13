#pragma once

#include <iostream>
#include <string>
#include <deque>

namespace astra
{
    using StringId = uint32_t;
    inline constexpr StringId INVALID_STRING_ID = std::numeric_limits<uint32_t>::max();

    class StringPool
    {
    public:
        StringPool() = default;
    }
}