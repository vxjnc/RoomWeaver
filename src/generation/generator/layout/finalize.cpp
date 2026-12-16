#include "finalize.hpp"

#include <algorithm>
#include <array>
#include <unordered_map>

#include <UTL/assertion.hpp>
#include <glm/common.hpp>

#include "generation/generator/rooms/variants.hpp"
#include "generation/models/room/socket_prefab.hpp"

namespace rw {
    namespace {
        // Socket segment with ordered endpoints.
        std::array<int, 4> segment_of(const SocketPrefab& socket) {
            const auto lo = glm::min(socket.start, socket.end);
            const auto hi = glm::max(socket.start, socket.end);

            return {lo.x, lo.y, hi.x, hi.y};
        }

        struct EquivalentTransform {
            RoomTransform transform;
            RoomGeometry geometry;
        };

        // Room data required when translating connections.
        struct FinalRoom {
            FlowNode::Id id;

            // Socket index in the variant geometry -> index in the selected geometry.
            std::vector<uint16_t> remap;

            // Socket IDs in the selected geometry.
            std::vector<SocketPrefab::Id> socket_ids;
        };
    }

    Layout finalize(const GenLayout& layout, const Flow& flow, std::span<const RoomPrefab> prefabs, RandomStream& rng) {
        std::unordered_map<RoomPrefab::Id, const RoomPrefab*> prefab_by_id;
        for (const RoomPrefab& prefab : prefabs) {
            prefab_by_id.emplace(prefab.id, &prefab);
        }

        Layout result;
        result.rooms.reserve(layout.rooms.size());

        std::unordered_map<uint32_t, FinalRoom> finals;

        for (const GenRoom& room : layout.rooms) {
            const RoomVariant& variant = *room.variant;
            const RoomPrefab& prefab = *prefab_by_id.at(variant.prefab_id);
            const auto key = geometry_key(variant.geometry);

            // All allowed transformations that produce the same geometry.
            std::vector<EquivalentTransform> equivalent;
            for_each_supported_transform(prefab.support_transformations, [&](RoomTransform transform) {
                auto geometry = prefab.geometry.transform_room_geometry(transform);
                if (geometry_key(geometry) == key) {
                    equivalent.push_back({transform, std::move(geometry)});
                }
            });

            ASSERT(!equivalent.empty(), "Variant has no equivalent transform in its prefab");

            EquivalentTransform& chosen = equivalent[rng.index(equivalent)];

            // Sockets are matched by segment: the index in the new geometry may differ.
            FinalRoom final_room{.id = flow.graph[room.node].id};
            const auto new_sockets = chosen.geometry.sockets();

            for (const SocketPrefab& socket : new_sockets) {
                final_room.socket_ids.push_back(socket.id);
            }

            for (const SocketPrefab& old_socket : variant.geometry.sockets()) {
                const auto segment = segment_of(old_socket);
                const auto it = std::ranges::find_if(
                    new_sockets, [&](const SocketPrefab& socket) { return segment_of(socket) == segment; });

                ASSERT(static_cast<bool>(it != new_sockets.end()), "Socket segment not found in equivalent geometry");

                final_room.remap.push_back(static_cast<uint16_t>(it - new_sockets.begin()));
            }

            result.rooms.emplace_back(final_room.id, variant.prefab_id, room.position, chosen.transform,
                                      std::move(chosen.geometry));
            result.rooms.back().role = prefab.role;

            finals.emplace(room.node, std::move(final_room));
        }

        result.connections.reserve(layout.connections.size());

        for (const GenConnection& connection : layout.connections) {
            const FinalRoom& a = finals.at(connection.node_a);
            const FinalRoom& b = finals.at(connection.node_b);

            PlacedConnection placed{
                .room_a_id = a.id,
                .socket_a_id = a.socket_ids[a.remap[connection.socket_a]],
                .room_b_id = b.id,
                .socket_b_id = b.socket_ids[b.remap[connection.socket_b]],
                .corridor_length = connection.corridor_length,
            };

            if (connection.door) {
                placed.door_a = connection.door->door_a;
                placed.door_b = connection.door->door_b;
            }

            if (connection.outline) {
                placed.outline = std::vector<glm::ivec2>(connection.outline->begin(), connection.outline->end());
            }

            result.connections.push_back(std::move(placed));
        }

        return result;
    }
}
