#pragma once

#include <optional>
#include <string>
#include <vector>

#include <glm/vec2.hpp>

#include "generation/models/flow/flow.hpp"
#include "generation/models/room/socket_prefab.hpp"

namespace rw {
    struct PlacedConnection {
        FlowNode::Id room_a_id;
        SocketPrefab::Id socket_a_id;

        FlowNode::Id room_b_id;
        SocketPrefab::Id socket_b_id;

        int corridor_length = 0;

        // The door window is in the local coordinates of each room (world coordinates: +position).
        // None, while the corridor is virtual (until the corridor placement stage).
        std::optional<std::pair<glm::ivec2, glm::ivec2>> door_a, door_b;

        // The corners of the corridor rectangle in world coordinates.
        // None, while the corridor is virtual (until the corridor placement stage).
        std::optional<std::vector<glm::ivec2>> outline;
    };
}
