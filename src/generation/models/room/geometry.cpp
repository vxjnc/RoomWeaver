#include "geometry.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <iterator>
#include <utility>

#include <UTL/assertion.hpp>
#include <glm/common.hpp>

namespace rw {
    namespace {
        using Point = RoomGeometry::Point;

        // (x', y') = (a*x + b*y, d*x + e*y); index = rotation bit number.
        constexpr std::array<std::array<int, 4>, 4> ROTATIONS_MATRICES{{
            {1, 0, 0, 1},   // Rotate0
            {0, -1, 1, 0},  // Rotate90
            {-1, 0, 0, -1}, // Rotate180
            {0, 1, -1, 0},  // Rotate270
        }};

        static_assert(std::countr_zero(std::to_underlying(RoomTransform::Rotate0)) == 0);
        static_assert(std::countr_zero(std::to_underlying(RoomTransform::Rotate90)) == 1);
        static_assert(std::countr_zero(std::to_underlying(RoomTransform::Rotate180)) == 2);
        static_assert(std::countr_zero(std::to_underlying(RoomTransform::Rotate270)) == 3);
    }

    RoomGeometry::RoomGeometry(std::vector<Point> outline, std::vector<SocketPrefab> sockets)
        : outline_(std::move(outline)), sockets_(std::move(sockets)) {
        // Bringing the outline to a canonical form
        double signed_area2 = 0;
        for (size_t i = 0; i < outline_.size(); ++i) {
            const auto& a = outline_[i];
            const auto& b = outline_[(i + 1) % outline_.size()];
            signed_area2 += static_cast<double>(a.x) * b.y - static_cast<double>(b.x) * a.y;
        }
        if (signed_area2 < 0) {
            std::ranges::reverse(outline_);
        }
        const auto first = std::ranges::min_element(
            outline_, [](const Point& a, const Point& b) { return a.x != b.x ? a.x < b.x : a.y < b.y; });
        std::ranges::rotate(outline_, first);

        polygon_.reserve(outline_.size());
        for (const Point& p : outline_) {
            polygon_.emplace_back(p.x, p.y);
        }

        // The probe is located at a half‑integer point, so I’m checking in doubled coordinates: everything is whole, no
        // rounding.
        socket_normals_.reserve(sockets_.size());

        const auto on_edge = [](Point p, Point a, Point b) {
            return p.x >= std::min(a.x, b.x) && p.x <= std::max(a.x, b.x) && p.y >= std::min(a.y, b.y) &&
                   p.y <= std::max(a.y, b.y);
        };

        for (const auto& socket : sockets_) {
            bool found = false;

            for (size_t i = 0; i < outline_.size(); ++i) {
                const Point a = outline_[i];
                const Point b = outline_[(i + 1) % outline_.size()];

                if (!on_edge(socket.start, a, b) || !on_edge(socket.end, a, b)) {
                    continue;
                }

                // Counterclockwise contour: the interior is to the left of the edge, the outer normal is to the right.
                const Point d{(b.x > a.x) - (b.x < a.x), (b.y > a.y) - (b.y < a.y)};
                socket_normals_.push_back({d.y, -d.x});
                found = true;
                break;
            }

            ASSERT(found, "Socket must lie on an outline edge");
        }
    }

    RoomGeometry RoomGeometry::transform_room_geometry(RoomTransform transform) const {
        const auto bits = std::to_underlying(transform);
        const auto rotation = bits & std::to_underlying(ROTATIONS_MASK);

        ASSERT(std::popcount(rotation) == 1, "transform must contain exactly one rotation");
        bool valid_flags = (bits & ~(std::to_underlying(ROTATIONS_MASK) | std::to_underlying(MIRRORS_MASK))) == 0;
        ASSERT(valid_flags, "transform contains unknown flags");

        const auto [a, b, d, e] = ROTATIONS_MATRICES[std::countr_zero(rotation)];
        const int mirror = (transform & RoomTransform::MirrorX) != RoomTransform::None ? -1 : 1;

        // Reflection before the turn.
        const auto apply = [&](Point p) {
            const int x = p.x * mirror;
            return Point{a * x + b * p.y, d * x + e * p.y};
        };

        std::vector<Point> outline;
        outline.reserve(outline_.size());
        std::ranges::transform(outline_, std::back_inserter(outline), apply);

        // Normalization: the bottom‑left corner of the bounding box is at (0, 0).
        const Point offset = transform_offset(transform);
        for (Point& p : outline) {
            p += offset;
        }

        std::vector<SocketPrefab> sockets;
        sockets.reserve(sockets_.size());
        for (const SocketPrefab& s : sockets_) {
            sockets.push_back({s.id, apply(s.start) + offset, apply(s.end) + offset});
        }

        return RoomGeometry(std::move(outline), std::move(sockets));
    }

    RoomGeometry::Point RoomGeometry::transform_offset(RoomTransform transform) const {
        const auto bits = std::to_underlying(transform);
        const auto rotation = bits & std::to_underlying(ROTATIONS_MASK);

        ASSERT(std::popcount(rotation) == 1, "transform must contain exactly one rotation");
        const bool valid_flags = (bits & ~(std::to_underlying(ROTATIONS_MASK) | std::to_underlying(MIRRORS_MASK))) == 0;
        ASSERT(valid_flags, "transform contains unknown flags");

        const auto [a, b, d, e] = ROTATIONS_MATRICES[std::countr_zero(rotation)];
        const int mirror = (transform & RoomTransform::MirrorX) != RoomTransform::None ? -1 : 1;

        const auto apply = [&](Point p) {
            const int x = p.x * mirror;
            return Point{a * x + b * p.y, d * x + e * p.y};
        };

        Point min = apply(outline_.front());
        for (const Point& p : outline_) {
            min = glm::min(min, apply(p));
        }
        return -min;
    }
}
