#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <glm/vec2.hpp>

#include "generation/models/flow/flow.hpp"
#include "generation/models/room/geometry.hpp"
#include "generation/models/room/prefab.hpp"
#include "generation/models/room/room_role.hpp"
#include "generation/models/room/transform.hpp"

namespace rw {
    class PlacedRoom {
    public:
        PlacedRoom(FlowNode::Id node_id, RoomPrefab::Id prefab_id, glm::ivec2 position, RoomTransform transform,
                   RoomGeometry geometry);

        // Node ID of the original Flow.
        FlowNode::Id node_id;

        // ID of the original RoomPrefab.
        RoomPrefab::Id prefab_id;

        // The selected transform.
        RoomTransform transform = RoomTransform::Rotate0;

        // Geometry after applying transform, but before position.
        RoomGeometry geometry;

        // Room role. Filled during finalization; before that, std::nullopt.
        std::optional<rw::RoomRole> role = std::nullopt;

        std::span<const glm::ivec2> world_outline() const { return world_outline_; }

        // Socket segment in world coordinates.
        std::pair<glm::ivec2, glm::ivec2> socket_segment(SocketPrefab::Id socket_id) const;

        glm::ivec2 position() const { return position_; }

    private:
        // Position of the bottom‑left corner of the bounding box.
        glm::ivec2 position_;

        std::vector<glm::ivec2> world_outline_;
    };
}
