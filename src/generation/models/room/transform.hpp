#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>

#include <magic_enum/magic_enum.hpp>
#include <magic_enum/magic_enum_bitwise.hpp>

namespace rw {
    enum class RoomTransform : uint32_t {
        None = uint32_t{0},
        Rotate0 = uint32_t{1} << 0,
        Rotate90 = uint32_t{1} << 1,
        Rotate180 = uint32_t{1} << 2,
        Rotate270 = uint32_t{1} << 3,

        MirrorX = uint32_t{1} << 4,
    };

    MAGIC_ENUM_DEFINE_BITWISE_OPERATORS(RoomTransform);

    inline constexpr std::array<RoomTransform, 4> ROTATIONS{
        RoomTransform::Rotate0,
        RoomTransform::Rotate90,
        RoomTransform::Rotate180,
        RoomTransform::Rotate270,
    };
    inline constexpr RoomTransform ROTATIONS_MASK = std::ranges::fold_left(ROTATIONS, RoomTransform{}, std::bit_or{});

    inline constexpr std::array<RoomTransform, 2> MIRRORS{
        RoomTransform::None,
        RoomTransform::MirrorX,
    };
    inline constexpr RoomTransform MIRRORS_MASK = std::ranges::fold_left(MIRRORS, RoomTransform{}, std::bit_or{});

    inline constexpr RoomTransform ALL_TRANSFORMS = [] {
        uint32_t bits = 0;
        for (const auto flag : magic_enum::enum_values<RoomTransform>()) {
            bits |= std::to_underlying(flag);
        }
        return static_cast<RoomTransform>(bits);
    }();

    template <typename F> constexpr void for_each_supported_transform(RoomTransform mask, F&& callback) {
        for (const RoomTransform rotation : ROTATIONS) {
            for (const RoomTransform mirror : MIRRORS) {
                const RoomTransform transform = rotation | mirror;

                if ((transform & ~mask) == RoomTransform::None) {
                    callback(transform);
                }
            }
        }
    }
}
