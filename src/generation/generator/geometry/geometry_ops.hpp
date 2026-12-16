#pragma once

#include <glm/vec2.hpp>

#include "generation/models/room/geometry.hpp"
#include "geometry/rect.hpp"

namespace rw {
    [[nodiscard]] RoomGeometry::Polygon translated(const RoomGeometry::Polygon& polygon, glm::ivec2 shift);

    // Room intersection area; shift = position(B) - position(A).
    [[nodiscard]] double overlap_area(const RoomGeometry& a, const RoomGeometry& b, glm::ivec2 shift);

    // Distance between rooms (0 when touching or overlapping).
    [[nodiscard]] double polygon_distance(const RoomGeometry& a, const RoomGeometry& b, glm::ivec2 shift);

    // Whether the rectangle overlaps the interior of the room at position.
    [[nodiscard]] bool rect_overlaps_room(const Rect2i& rect, const RoomGeometry& room, glm::ivec2 position);

    // Whether the rectangle is closer to the room than gap (touching and overlapping count).
    [[nodiscard]] bool rect_closer_than_room(const Rect2i& rect, const RoomGeometry& room, glm::ivec2 position,
                                             int gap);

    // Strictly inside. The result is undefined for points exactly on the boundary.
    [[nodiscard]] bool point_in_polygon(const RoomGeometry::Polygon& polygon, glm::vec2 point);
}
