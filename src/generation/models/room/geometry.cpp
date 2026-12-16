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

        // The minimum corner of the outline after the transform, before normalization.
        Point transformed_min(std::span<const Point> outline, const TransformMatrix& matrix) {
            Point min = matrix(outline.front());
            for (const Point& p : outline) {
                min = glm::min(min, matrix(p));
            }
            return min;
        }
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
        const TransformMatrix matrix = TransformMatrix::from(transform);

        // Normalization: the bottom-left corner of the bounding box is at (0, 0).
        const Point offset = -transformed_min(outline_, matrix);

        std::vector<Point> outline;
        outline.reserve(outline_.size());
        for (const Point& p : outline_) {
            outline.push_back(matrix(p) + offset);
        }

        std::vector<SocketPrefab> sockets;
        sockets.reserve(sockets_.size());
        for (const SocketPrefab& s : sockets_) {
            sockets.push_back({s.id, matrix(s.start) + offset, matrix(s.end) + offset});
        }

        return RoomGeometry(std::move(outline), std::move(sockets));
    }

    RoomGeometry::Point RoomGeometry::transform_offset(RoomTransform transform) const {
        return -transformed_min(outline_, TransformMatrix::from(transform));
    }
}
