#pragma once

#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "generation/generator/chains/decomposition.hpp"
#include "generation/generator/connections/config_space.hpp"
#include "generation/generator/layout/layout_state.hpp"
#include "generation/generator/rooms/variants.hpp"
#include "generation/models/flow/flow.hpp"
#include "generation/models/room/prefab.hpp"
#include "random/rng.hpp"

namespace rw {
    [[nodiscard]] GenLayout extend_layout(GenLayout layout, const GenRoom& room,
                                          std::span<const GenConnection> connections);

    // Connections between the new room and neighbors for which its position is valid.
    // Each neighbor gets a distinct socket of the new room, maximizing the total number of connections.
    [[nodiscard]] std::vector<GenConnection> connect_room(uint32_t node, const RoomVariant& variant,
                                                          glm::ivec2 position, std::span<const GenRoom> neighbors,
                                                          ConfigSpaceBuilder& builder, const UsedSockets& used);

    // Places chain nodes one by one. Returns the new layout and the total placement energy.
    [[nodiscard]] std::optional<std::pair<GenLayout, int>>
    place_chain(const chains::Chain& chain, GenLayout layout, const Flow& flow, std::span<const RoomPrefab> prefabs,
                const VariantTable& table, ConfigSpaceBuilder& builder, RandomStream& rng);

    // Prefab indices matching the node: same role and enough sockets for its degree.
    [[nodiscard]] std::vector<size_t> prefab_options(const Flow::BoostGraph& graph, uint32_t node,
                                                     std::span<const RoomPrefab> prefabs);

    // Already placed neighbors of the node, sorted by vertex index.
    [[nodiscard]] std::vector<GenRoom> placed_neighbors(const Flow::BoostGraph& graph, const GenLayout& layout,
                                                        uint32_t node);

    [[nodiscard]] std::vector<PlacedVariant> as_placed_variants(std::span<const GenRoom> rooms);
}
