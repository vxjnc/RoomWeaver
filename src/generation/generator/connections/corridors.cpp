#include "corridors.hpp"

#include <algorithm>
#include <array>

#include "generation/generator/geometry/geometry_ops.hpp"

namespace rw {
    namespace {
        struct Option {
            GenConnection connection;
            Rect2i rect;
        };

        // Door opening A, extended by `length` along the outward normal, in world coordinates.
        std::array<glm::ivec2, 4> corridor_outline(const GenRoom& room, const Segment& door, glm::ivec2 normal,
                                                   int length) {
            const glm::ivec2 push = normal * length;
            const glm::ivec2 start = door.first + room.position;
            const glm::ivec2 end = door.second + room.position;

            return {start, end, end + push, start + push};
        }

        // Edge-based backtracking: one variant per edge, distinct sockets, non-overlapping corridors.
        struct Chooser {
            std::span<const std::vector<Option>> groups;

            std::vector<const Option*> chosen;
            std::vector<uint64_t> taken;

            bool search(size_t index) {
                if (index == groups.size()) {
                    return true;
                }

                for (const Option& option : groups[index]) {
                    const GenConnection& c = option.connection;
                    const uint64_t key_a = socket_key(c.node_a, c.socket_a);
                    const uint64_t key_b = socket_key(c.node_b, c.socket_b);

                    if (std::ranges::contains(taken, key_a) || std::ranges::contains(taken, key_b)) {
                        continue;
                    }

                    if (std::ranges::any_of(chosen,
                                            [&](const Option* other) { return option.rect.intersects(other->rect); })) {
                        continue;
                    }

                    chosen.push_back(&option);
                    taken.push_back(key_a);
                    taken.push_back(key_b);

                    if (search(index + 1)) {
                        return true;
                    }

                    chosen.pop_back();
                    taken.pop_back();
                    taken.pop_back();
                }

                return false;
            }
        };

        bool is_chain_edge(const chains::Chain& chain, const GenConnection& connection) {
            return std::ranges::any_of(chain.edges, [&](const auto& edge) {
                return (edge.first == connection.node_a && edge.second == connection.node_b) ||
                       (edge.first == connection.node_b && edge.second == connection.node_a);
            });
        }
    }

    std::optional<GenLayout> place_corridors(const chains::Chain& chain, const GenLayout& layout,
                                             ConfigSpaceBuilder& builder, int min_room_distance, RandomStream& rng) {
        // Connections outside this chain remain unchanged; their sockets and corridors are occupied.
        std::vector<GenConnection> fixed;
        for (const GenConnection& connection : layout.connections) {
            if (!is_chain_edge(chain, connection)) {
                fixed.push_back(connection);
            }
        }

        const UsedSockets used = used_sockets(fixed);

        std::vector<Rect2i> fixed_corridors;
        for (const GenConnection& connection : fixed) {
            if (connection.outline) {
                fixed_corridors.push_back(Rect2i::bounding(*connection.outline));
            }
        }

        std::vector<std::vector<Option>> groups;
        groups.reserve(chain.edges.size());

        for (const auto& [u, v] : chain.edges) {
            const GenRoom& a = *layout.find(u);
            const GenRoom& b = *layout.find(v);

            const glm::ivec2 shift = b.position - a.position;
            const ConfigSpace& space = builder.pair(*a.variant, *b.variant);

            const auto blocked = [&](const Rect2i& rect) {
                for (const GenRoom& room : layout.rooms) {
                    const RoomGeometry& geometry = room.variant->geometry;

                    if (rect_overlaps_room(rect, geometry, room.position)) {
                        return true;
                    }

                    // The two rooms can touch each other, but not any others.
                    const bool own = room.node == u || room.node == v;
                    if (!own && rect_closer_than_room(rect, geometry, room.position, min_room_distance)) {
                        return true;
                    }
                }

                return std::ranges::any_of(fixed_corridors,
                                           [&](const Rect2i& corridor) { return rect.intersects(corridor); });
            };

            std::vector<Option> options;

            if (const auto it = space.find(shift); it != space.end()) {
                for (const SocketLink& link : it->second) {
                    if (used.contains(socket_key(u, link.socket_a)) || used.contains(socket_key(v, link.socket_b))) {
                        continue;
                    }

                    const glm::ivec2 normal = a.variant->geometry.socket_normals()[link.socket_a];

                    for (const DoorWindow& window : door_windows(a.variant->geometry, b.variant->geometry, link, shift,
                                                                 builder.corridor_width())) {
                        const auto outline = corridor_outline(a, window.door_a, normal, link.corridor_length);
                        const Rect2i rect = Rect2i::bounding(outline);

                        if (blocked(rect)) {
                            continue;
                        }

                        options.push_back(Option{
                            .connection =
                                GenConnection{
                                    .node_a = u,
                                    .socket_a = link.socket_a,
                                    .node_b = v,
                                    .socket_b = link.socket_b,
                                    .corridor_length = link.corridor_length,
                                    .door = window,
                                    .outline = outline,
                                },
                            .rect = rect,
                        });
                    }
                }
            }

            if (options.empty()) {
                return std::nullopt;
            }

            // First, a random connection (sockets and length), then a random opening within it.
            groups.push_back(grouped_shuffle(
                std::move(options),
                [](const Option& option) {
                    const GenConnection& c = option.connection;
                    return (uint64_t{c.socket_a} << 48) | (uint64_t{c.socket_b} << 32) |
                           static_cast<uint32_t>(c.corridor_length);
                },
                rng));
        }

        Chooser chooser{.groups = groups};
        if (!chooser.search(0)) {
            return std::nullopt;
        }

        GenLayout result{layout.rooms, std::move(fixed)};
        result.connections.reserve(chooser.chosen.size());
        for (const Option* option : chooser.chosen) {
            result.connections.push_back(option->connection);
        }

        return result;
    }
}
