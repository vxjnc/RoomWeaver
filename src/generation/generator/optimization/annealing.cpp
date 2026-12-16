#include "annealing.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

#include "generation/generator/rooms/placement.hpp"

namespace rw {
    namespace {
        struct Proposal {
            const RoomVariant* variant;
            glm::ivec2 position;
        };

        std::optional<Proposal> propose(const GenRoom& room, const GenLayout& layout, const Flow::BoostGraph& graph,
                                        std::span<const RoomPrefab> prefabs, const VariantTable& table,
                                        ConfigSpaceBuilder& builder, double shape_probability, RandomStream& rng) {
            if (rng.chance(shape_probability)) {
                // Change variant, keep position unchanged.
                const auto options = prefab_options(graph, room.node, prefabs);
                const auto variants = table.of_prefab(options[rng.index(options)]);
                const RoomVariant& variant = variants[rng.index(variants)];

                if (variant.id == room.variant->id) {
                    return std::nullopt;
                }

                return Proposal{&variant, room.position};
            }

            // Shift into the valid region relative to placed neighbors.
            const auto neighbors = placed_neighbors(graph, layout, room.node);

            if (neighbors.empty()) {
                return std::nullopt;
            }

            auto candidates = candidate_positions(builder, *room.variant, as_placed_variants(neighbors));
            std::erase_if(candidates, [&](const Candidate& candidate) { return candidate.position == room.position; });

            if (candidates.empty()) {
                return std::nullopt;
            }

            return Proposal{room.variant, pick_candidate(candidates, rng).position};
        }

        // Connections of the moved room are recalculated; all others remain unchanged.
        GenLayout relocate(const GenLayout& layout, uint32_t node, const Proposal& proposal,
                           const Flow::BoostGraph& graph, ConfigSpaceBuilder& builder) {
            GenLayout result;
            result.rooms = layout.rooms;

            for (GenRoom& room : result.rooms) {
                if (room.node == node) {
                    room.variant = proposal.variant;
                    room.position = proposal.position;
                }
            }

            for (const GenConnection& connection : layout.connections) {
                if (connection.node_a != node && connection.node_b != node) {
                    result.connections.push_back(connection);
                }
            }

            const auto neighbors = placed_neighbors(graph, layout, node);
            const auto connections = connect_room(node, *proposal.variant, proposal.position, neighbors, builder,
                                                  used_sockets(result.connections));

            result.connections.insert(result.connections.end(), connections.begin(), connections.end());

            return result;
        }
    }

    GenLayout anneal_chain(GenLayout layout, const chains::Chain& chain, const Flow& flow,
                           std::span<const RoomPrefab> prefabs, const VariantTable& table, ConfigSpaceBuilder& builder,
                           EnergyModel& energy_model, const AnnealingParams& params, RandomStream& rng) {
        const auto& graph = flow.graph;

        GenLayout current = std::move(layout);
        double current_energy = energy_model.layout_energy(current);

        GenLayout best = current;
        double best_energy = current_energy;

        const double ratio = params.t_end / params.t_start;
        const int last_step = std::max(1, params.iterations - 1);

        for (int step = 0; step < params.iterations; ++step) {
            if (current_energy <= EPSILON) {
                // The accumulated energy may have drifted from the exact value, so recalculate it.
                current_energy = energy_model.layout_energy(current);

                if (current_energy <= EPSILON) {
                    return current;
                }
            }

            const double temperature = params.t_start * std::pow(ratio, static_cast<double>(step) / last_step);

            const uint32_t node = chain.nodes[rng.index(chain.nodes)];
            const GenRoom room = *current.find(node);

            const auto proposal =
                propose(room, current, graph, prefabs, table, builder, params.shape_change_probability, rng);

            if (!proposal) {
                continue;
            }

            GenLayout candidate = relocate(current, node, *proposal, graph, builder);

            const double delta = energy_model.room_energy(candidate, node) - energy_model.room_energy(current, node);

            if (delta <= 0 || rng.chance(std::exp(-delta / temperature))) {
                current = std::move(candidate);
                current_energy += delta;

                if (current_energy < best_energy) {
                    best = current;
                    best_energy = current_energy;
                }
            }
        }

        return best;
    }
}
