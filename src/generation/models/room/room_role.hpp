#pragma once

#include <cstdint>

namespace rw {
    enum class RoomRole : uint32_t {
        Start,
        Normal,
        Reward,
        Shop,
        Finale,
        Count,
    };
}
