#pragma once

#include <algorithm>
#include <cmath>
#include <span>

#include <UTL/assertion.hpp>
#include <glm/common.hpp>
#include <glm/vec2.hpp>

namespace rw {
    // Axis-aligned rectangle.
    //
    // Boundaries: left and top are inclusive, right and bottom (end) are exclusive.
    // Rectangles that only touch at the edges do not intersect.
    // Size must not be negative.
    template <typename T> struct Rect {
        using Vec = glm::vec<2, T>;

        Vec position{};
        Vec size{};

        constexpr Rect() = default;
        constexpr Rect(Vec position, Vec size) : position(position), size(size) {}
        constexpr Rect(T x, T y, T width, T height) : position(x, y), size(width, height) {}

        static Rect bounding(std::span<const Vec> points) {
            ASSERT(!points.empty(), "bounding of empty point set");
            Vec min = points.front();
            Vec max = points.front();
            for (const Vec& p : points) {
                min = glm::min(min, p);
                max = glm::max(max, p);
            }
            return Rect{min, max - min};
        }

        constexpr bool operator==(const Rect&) const = default;

        // The first point beyond the right and lower boundaries.
        constexpr Vec end() const { return position + size; }

        // For an integer rectangle, the result is rounded down.
        constexpr Vec center() const { return position + size / T(2); }

        constexpr bool contains(Vec point) const {
            return point.x >= position.x && point.y >= position.y && point.x < end().x && point.y < end().y;
        }

        constexpr bool intersects(const Rect& other) const {
            return position.x < other.end().x && end().x > other.position.x && position.y < other.end().y &&
                   end().y > other.position.y;
        }

        // Expands the rectangle by amount on each side. A negative value compresses it.
        constexpr Rect grow(T amount) const { return {position - Vec(amount), size + Vec(amount * T(2))}; }

        // The smallest rectangle containing both.
        constexpr Rect merge(const Rect& other) const {
            const Vec newPosition{std::min(position.x, other.position.x), std::min(position.y, other.position.y)};
            const Vec newEnd{std::max(end().x, other.end().x), std::max(end().y, other.end().y)};
            return {newPosition, newEnd - newPosition};
        }

        // The square of the minimum Euclidean distance to another rectangle.
        // Returns 0 if the rectangles intersect or touch.
        constexpr float distance2(const Rect& other) const {
            const float ax0 = static_cast<float>(position.x);
            const float ay0 = static_cast<float>(position.y);
            const float ax1 = ax0 + static_cast<float>(size.x);
            const float ay1 = ay0 + static_cast<float>(size.y);

            const float bx0 = static_cast<float>(other.position.x);
            const float by0 = static_cast<float>(other.position.y);
            const float bx1 = bx0 + static_cast<float>(other.size.x);
            const float by1 = by0 + static_cast<float>(other.size.y);

            const float dx = std::max({0.f, bx0 - ax1, ax0 - bx1});
            const float dy = std::max({0.f, by0 - ay1, ay0 - by1});

            return dx * dx + dy * dy;
        }

        // The minimum Euclidean distance to another rectangle.
        constexpr float distance(const Rect& other) const { return std::sqrt(distance2(other)); }
    };

    using Rect2 = Rect<float>;
    using Rect2i = Rect<int>;
}
