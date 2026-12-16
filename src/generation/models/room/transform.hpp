#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>

#include <UTL/assertion.hpp>
#include <glm/vec2.hpp>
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

    // (x', y') = (a*x + b*y, d*x + e*y); index = rotation bit number.
    inline constexpr std::array<std::array<int, 4>, 4> ROTATIONS_MATRICES{{
        {1, 0, 0, 1},   // Rotate0
        {0, -1, 1, 0},  // Rotate90
        {-1, 0, 0, -1}, // Rotate180
        {0, 1, -1, 0},  // Rotate270
    }};

    static_assert(std::countr_zero(std::to_underlying(RoomTransform::Rotate0)) == 0);
    static_assert(std::countr_zero(std::to_underlying(RoomTransform::Rotate90)) == 1);
    static_assert(std::countr_zero(std::to_underlying(RoomTransform::Rotate180)) == 2);
    static_assert(std::countr_zero(std::to_underlying(RoomTransform::Rotate270)) == 3);

    // Mirror along X first, then rotate around the origin. The result is not normalized (not moved to (0, 0)).
    class TransformMatrix {
    public:
        // The transform must contain exactly one rotation and no unknown flags.
        [[nodiscard]] static TransformMatrix from(RoomTransform transform) {
            const auto bits = std::to_underlying(transform);
            const auto rotation = bits & std::to_underlying(ROTATIONS_MASK);

            ASSERT(std::popcount(rotation) == 1, "transform must contain exactly one rotation");
            const bool valid_flags =
                (bits & ~(std::to_underlying(ROTATIONS_MASK) | std::to_underlying(MIRRORS_MASK))) == 0;
            ASSERT(valid_flags, "transform contains unknown flags");

            const auto [a, b, d, e] = ROTATIONS_MATRICES[std::countr_zero(rotation)];
            const int mirror = (transform & RoomTransform::MirrorX) != RoomTransform::None ? -1 : 1;

            return TransformMatrix{a, b, d, e, mirror};
        }

        [[nodiscard]] constexpr glm::ivec2 operator()(glm::ivec2 p) const noexcept {
            const int x = p.x * mirror_;
            return {a_ * x + b_ * p.y, d_ * x + e_ * p.y};
        }

        // Where the unit vectors go (the columns of the matrix, mirror included).
        [[nodiscard]] constexpr glm::ivec2 x_axis() const noexcept { return {a_ * mirror_, d_ * mirror_}; }
        [[nodiscard]] constexpr glm::ivec2 y_axis() const noexcept { return {b_, e_}; }

    private:
        constexpr TransformMatrix(int a, int b, int d, int e, int mirror) noexcept
            : a_(a), b_(b), d_(d), e_(e), mirror_(mirror) {}

        int a_, b_, d_, e_, mirror_;
    };
}
