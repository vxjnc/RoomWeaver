#pragma once

#include <span>
#include <vector>

#include <clipper2/clipper.h>
#include <glm/vec2.hpp>

#include "generation/models/room/socket_prefab.hpp"
#include "generation/models/room/transform.hpp"

namespace rw {
    class RoomGeometry {
    public:
        using Point = glm::ivec2;
        // Positive orientation, without a terminating point.
        using Polygon = Clipper2Lib::Path64;

        RoomGeometry(std::vector<Point> outline, std::vector<SocketPrefab> sockets);

        // In canonical order
        [[nodiscard]] std::span<const Point> outline() const noexcept { return outline_; }
        [[nodiscard]] std::span<const SocketPrefab> sockets() const noexcept { return sockets_; }

        [[nodiscard]] const Polygon& polygon() const noexcept { return polygon_; }
        [[nodiscard]] std::span<const Point> socket_normals() const noexcept { return socket_normals_; }

        [[nodiscard]] RoomGeometry transform_room_geometry(RoomTransform transform) const;

        [[nodiscard]] Point transform_offset(RoomTransform transform) const;

    private:
        std::vector<Point> outline_;
        std::vector<SocketPrefab> sockets_;

        Polygon polygon_;
        std::vector<Point> socket_normals_;
    };
}
