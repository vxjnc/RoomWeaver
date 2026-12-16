#pragma once

#include <optional>

#include "generation/generator/chains/decomposition.hpp"
#include "generation/generator/connections/config_space.hpp"
#include "generation/generator/layout/layout_state.hpp"
#include "random/rng.hpp"

namespace rw {
    // Replaces virtual chain edge connections with actual corridors (door openings and outlines).
    // A corridor does not intersect rooms or other corridors and stays at least min_room_distance away from all rooms
    // except its two own. Returns nullopt if placement fails.
    [[nodiscard]] std::optional<GenLayout> place_corridors(const chains::Chain& chain, const GenLayout& layout,
                                                           ConfigSpaceBuilder& builder, int min_room_distance,
                                                           RandomStream& rng);
}
