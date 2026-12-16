#include "placement.hpp"

#include <algorithm>
#include <format>

#include <UTL/assertion.hpp>
#include <boost/graph/adjacency_list.hpp>

namespace rw {
    namespace {
        // Enumeration: each neighbor gets its own connection (or none), and the new room's sockets are not reused.
        struct SocketAssigner {
            std::span<const std::vector<const SocketLink*>> choices;

            std::vector<const SocketLink*> current;
            std::vector<const SocketLink*> best;
            std::vector<uint16_t> taken;
            int best_count = -1;

            void search(size_t index) {
                if (index == choices.size()) {
                    const int count = static_cast<int>(
                        std::ranges::count_if(current, [](const SocketLink* link) { return link != nullptr; }));

                    if (count > best_count) {
                        best = current;
                        best_count = count;
                    }

                    return;
                }

                for (const SocketLink* link : choices[index]) {
                    if (std::ranges::contains(taken, link->socket_b)) {
                        continue;
                    }

                    taken.push_back(link->socket_b);
                    current.push_back(link);
                    search(index + 1);
                    current.pop_back();
                    taken.pop_back();
                }

                current.push_back(nullptr);
                search(index + 1);
                current.pop_back();
            }
        };

        struct Evaluation {
            int energy;
            std::vector<GenConnection> connections;
        };

        // Energy: unsatisfied neighbors plus overlaps with already placed rooms.
        Evaluation evaluate(uint32_t node, const RoomVariant& variant, glm::ivec2 position,
                            std::span<const GenRoom> neighbors, const GenLayout& layout, ConfigSpaceBuilder& builder,
                            const UsedSockets& used) {
            auto connections = connect_room(node, variant, position, neighbors, builder, used);

            int overlaps = 0;
            for (const GenRoom& placed : layout.rooms) {
                if (rooms_overlap(placed.variant->geometry, variant.geometry, position - placed.position)) {
                    ++overlaps;
                }
            }

            const int energy = static_cast<int>(neighbors.size()) - static_cast<int>(connections.size()) + overlaps;

            return {energy, std::move(connections)};
        }

        std::optional<std::pair<GenLayout, int>> place_node(uint32_t node, const GenLayout& layout,
                                                            const Flow::BoostGraph& graph,
                                                            std::span<const RoomPrefab> prefabs,
                                                            const VariantTable& table, ConfigSpaceBuilder& builder,
                                                            RandomStream& rng) {
            auto options = prefab_options(graph, node, prefabs);

            if (layout.rooms.empty()) {
                const auto variants = table.of_prefab(options[rng.index(options)]);
                const RoomVariant& variant = variants[rng.index(variants)];

                return std::pair{extend_layout(layout, GenRoom{node, &variant, {0, 0}}, {}), 0};
            }

            rng.shuffle(options);

            const std::vector<GenRoom> neighbors = placed_neighbors(graph, layout, node);
            const std::vector<PlacedVariant> states = as_placed_variants(neighbors);

            const UsedSockets used = used_sockets(layout.connections);

            struct Best {
                int energy;
                const RoomVariant* variant;
                glm::ivec2 position;
                std::vector<GenConnection> connections;
            };
            std::optional<Best> best;

            for (const size_t prefab_index : options) {
                std::vector<const RoomVariant*> shuffled;
                for (const RoomVariant& variant : table.of_prefab(prefab_index)) {
                    shuffled.push_back(&variant);
                }
                rng.shuffle(shuffled);

                for (const RoomVariant* variant : shuffled) {
                    auto candidates = sampling_order(candidate_positions(builder, *variant, states), rng);

                    for (const Candidate& candidate : candidates) {
                        auto evaluation =
                            evaluate(node, *variant, candidate.position, neighbors, layout, builder, used);

                        if (evaluation.energy == 0) {
                            return std::pair{extend_layout(layout, GenRoom{node, variant, candidate.position},
                                                           evaluation.connections),
                                             0};
                        }

                        if (!best || evaluation.energy < best->energy) {
                            best =
                                Best{evaluation.energy, variant, candidate.position, std::move(evaluation.connections)};
                        }
                    }
                }
            }

            if (!best) {
                return std::nullopt;
            }

            return std::pair{extend_layout(layout, GenRoom{node, best->variant, best->position}, best->connections),
                             best->energy};
        }
    }

    std::vector<size_t> prefab_options(const Flow::BoostGraph& graph, uint32_t node,
                                       std::span<const RoomPrefab> prefabs) {
        const auto role = graph[node].role;
        const size_t degree = boost::degree(node, graph);

        std::vector<size_t> options;
        for (size_t i = 0; i < prefabs.size(); ++i) {
            if (prefabs[i].role == role && prefabs[i].geometry.sockets().size() >= degree) {
                options.push_back(i);
            }
        }

        ASSERT(!options.empty(),
               std::format("No room prefab for node '{}' (matching role and {}+ sockets)", graph[node].id.get(), degree)
                   .c_str());

        return options;
    }

    std::vector<GenRoom> placed_neighbors(const Flow::BoostGraph& graph, const GenLayout& layout, uint32_t node) {
        std::vector<uint32_t> adjacent;
        for (auto [it, end] = boost::adjacent_vertices(node, graph); it != end; ++it) {
            adjacent.push_back(static_cast<uint32_t>(*it));
        }
        std::ranges::sort(adjacent);

        std::vector<GenRoom> neighbors;
        for (const uint32_t other : adjacent) {
            if (const GenRoom* room = layout.find(other)) {
                neighbors.push_back(*room);
            }
        }

        return neighbors;
    }

    std::vector<PlacedVariant> as_placed_variants(std::span<const GenRoom> rooms) {
        std::vector<PlacedVariant> states;
        states.reserve(rooms.size());

        for (const GenRoom& room : rooms) {
            states.push_back({*room.variant, room.position});
        }

        return states;
    }

    GenLayout extend_layout(GenLayout layout, const GenRoom& room, std::span<const GenConnection> connections) {
        layout.rooms.push_back(room);
        layout.connections.insert(layout.connections.end(), connections.begin(), connections.end());

        return layout;
    }

    std::vector<GenConnection> connect_room(uint32_t node, const RoomVariant& variant, glm::ivec2 position,
                                            std::span<const GenRoom> neighbors, ConfigSpaceBuilder& builder,
                                            const UsedSockets& used) {
        std::vector<std::vector<const SocketLink*>> choices;
        choices.reserve(neighbors.size());

        for (const GenRoom& room : neighbors) {
            auto& options = choices.emplace_back();

            const ConfigSpace& space = builder.pair(*room.variant, variant);

            if (const auto it = space.find(position - room.position); it != space.end()) {
                for (const SocketLink& link : it->second) {
                    if (!used.contains(socket_key(room.node, link.socket_a))) {
                        options.push_back(&link);
                    }
                }
            }
        }

        SocketAssigner assigner{.choices = choices};
        assigner.search(0);

        std::vector<GenConnection> connections;
        for (size_t i = 0; i < neighbors.size(); ++i) {
            const SocketLink* link = assigner.best[i];

            if (link == nullptr) {
                continue;
            }

            connections.push_back(GenConnection{
                .node_a = neighbors[i].node,
                .socket_a = link->socket_a,
                .node_b = node,
                .socket_b = link->socket_b,
                .corridor_length = link->corridor_length,
            });
        }

        return connections;
    }

    std::optional<std::pair<GenLayout, int>> place_chain(const chains::Chain& chain, GenLayout layout, const Flow& flow,
                                                         std::span<const RoomPrefab> prefabs, const VariantTable& table,
                                                         ConfigSpaceBuilder& builder, RandomStream& rng) {
        int total = 0;

        for (const uint32_t node : chain.nodes) {
            auto placed = place_node(node, layout, flow.graph, prefabs, table, builder, rng);

            if (!placed) {
                return std::nullopt;
            }

            layout = std::move(placed->first);
            total += placed->second;
        }

        return std::pair{std::move(layout), total};
    }
}
