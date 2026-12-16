#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <unordered_set>
#include <vector>

#include <glm/vec2.hpp>

#include "generation/generator/connections/config_space.hpp"
#include "generation/generator/rooms/variants.hpp"

namespace rw {
    struct GenRoom {
        uint32_t node; // Flow vertex index
        const RoomVariant* variant;
        glm::ivec2 position;
    };

    struct GenConnection {
        uint32_t node_a;
        uint16_t socket_a;
        uint32_t node_b;
        uint16_t socket_b;
        int corridor_length;

        // Set when corridors are placed; until then, the corridor is virtual.
        // door_a in A's local coordinates, door_b in B's local coordinates.
        std::optional<DoorWindow> door;
        // Corridor rectangle corners in world coordinates.
        std::optional<std::array<glm::ivec2, 4>> outline;
    };

    struct GenLayout {
        std::vector<GenRoom> rooms;
        std::vector<GenConnection> connections;

        [[nodiscard]] const GenRoom* find(uint32_t node) const {
            for (const GenRoom& room : rooms) {
                if (room.node == node) {
                    return &room;
                }
            }

            return nullptr;
        }
    };

    // Occupied sockets: key (node, socket index).
    using UsedSockets = std::unordered_set<uint64_t>;

    [[nodiscard]] inline uint64_t socket_key(uint32_t node, uint16_t socket) { return (uint64_t{node} << 16) | socket; }

    [[nodiscard]] inline UsedSockets used_sockets(std::span<const GenConnection> connections) {
        UsedSockets used;
        used.reserve(connections.size() * 2);

        for (const GenConnection& connection : connections) {
            used.insert(socket_key(connection.node_a, connection.socket_a));
            used.insert(socket_key(connection.node_b, connection.socket_b));
        }

        return used;
    }
}
