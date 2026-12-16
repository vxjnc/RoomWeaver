#include "geometry_ops.hpp"

#include <algorithm>
#include <vector>

#include <glm/common.hpp>

namespace rw {
    namespace {
        using Clipper2Lib::Point64;

        RoomGeometry::Polygon to_polygon(const Rect2i& rect) {
            const glm::ivec2 min = rect.position;
            const glm::ivec2 max = rect.end();

            // Same orientation as RoomGeometry::polygon().
            return {{min.x, min.y}, {max.x, min.y}, {max.x, max.y}, {min.x, max.y}};
        }

        double intersection_area(const RoomGeometry::Polygon& a, const RoomGeometry::Polygon& b) {
            return Clipper2Lib::Area(Clipper2Lib::Intersect({a}, {b}, Clipper2Lib::FillRule::NonZero));
        }

        double point_segment_distance(Point64 p, Point64 a, Point64 b) {
            const double abx = static_cast<double>(b.x - a.x);
            const double aby = static_cast<double>(b.y - a.y);
            const double apx = static_cast<double>(p.x - a.x);
            const double apy = static_cast<double>(p.y - a.y);

            const double len2 = abx * abx + aby * aby;
            const double t = len2 > 0.0 ? std::clamp((apx * abx + apy * aby) / len2, 0.0, 1.0) : 0.0;

            return std::hypot(apx - t * abx, apy - t * aby);
        }

        int orientation(Point64 a, Point64 b, Point64 c) {
            const int64_t cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
            return (cross > 0) - (cross < 0);
        }

        // Only proper intersections; touching and collinearity are handled by point-to-segment distance (which will be
        // 0).
        bool segments_cross(Point64 a, Point64 b, Point64 c, Point64 d) {
            return orientation(a, b, c) * orientation(a, b, d) < 0 && orientation(c, d, a) * orientation(c, d, b) < 0;
        }

        // 0 for intersections, touching, and containment.
        double distance_between(const RoomGeometry::Polygon& a, const RoomGeometry::Polygon& b) {
            double best = std::numeric_limits<double>::max();

            for (size_t i = 0; i < a.size(); ++i) {
                const Point64 a0 = a[i];
                const Point64 a1 = a[(i + 1) % a.size()];

                for (size_t j = 0; j < b.size(); ++j) {
                    const Point64 b0 = b[j];
                    const Point64 b1 = b[(j + 1) % b.size()];

                    if (segments_cross(a0, a1, b0, b1)) {
                        return 0.0;
                    }

                    best = std::min({best, point_segment_distance(a0, b0, b1), point_segment_distance(a1, b0, b1),
                                     point_segment_distance(b0, a0, a1), point_segment_distance(b1, a0, a1)});
                }
            }

            // Boundaries do not touch, but one polygon may lie entirely inside the other.
            if (best > 0.0 &&
                (point_in_polygon(a, glm::vec2(b[0].x, b[0].y)) || point_in_polygon(b, glm::vec2(a[0].x, a[0].y)))) {
                return 0.0;
            }

            return best;
        }

        Rect2i room_rect(const RoomGeometry& room, glm::ivec2 position) {
            Rect2i rect = Rect2i::bounding(room.outline());
            rect.position += position;
            return rect;
        }
    }

    RoomGeometry::Polygon translated(const RoomGeometry::Polygon& polygon, glm::ivec2 shift) {
        return Clipper2Lib::TranslatePath<int64_t>(polygon, shift.x, shift.y);
    }

    double overlap_area(const RoomGeometry& a, const RoomGeometry& b, glm::ivec2 shift) {
        return intersection_area(a.polygon(), translated(b.polygon(), shift));
    }

    double polygon_distance(const RoomGeometry& a, const RoomGeometry& b, glm::ivec2 shift) {
        return distance_between(a.polygon(), translated(b.polygon(), shift));
    }

    bool rect_overlaps_room(const Rect2i& rect, const RoomGeometry& room, glm::ivec2 position) {
        if (!rect.intersects(room_rect(room, position))) {
            return false;
        }

        return intersection_area(to_polygon(rect), translated(room.polygon(), position)) > 0;
    }

    bool rect_closer_than_room(const Rect2i& rect, const RoomGeometry& room, glm::ivec2 position, int gap) {
        if (gap <= 0 || rect.distance2(room_rect(room, position)) >= gap * gap) {
            return false;
        }

        return distance_between(to_polygon(rect), translated(room.polygon(), position)) < gap;
    }

    bool point_in_polygon(const RoomGeometry::Polygon& polygon, glm::vec2 point) {
        bool inside = false;

        for (size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
            const auto& a = polygon[i];
            const auto& b = polygon[j];

            if ((a.y > point.y) == (b.y > point.y)) {
                continue;
            }

            const double cross_x =
                static_cast<double>(b.x - a.x) * (point.y - static_cast<double>(a.y)) / static_cast<double>(b.y - a.y) +
                static_cast<double>(a.x);

            if (point.x < cross_x) {
                inside = !inside;
            }
        }

        return inside;
    }
}
