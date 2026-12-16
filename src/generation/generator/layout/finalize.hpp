#pragma once

#include <span>

#include "generation/generator/layout/layout_state.hpp"
#include "generation/models/flow/flow.hpp"
#include "generation/models/layout/layout.hpp"
#include "generation/models/room/prefab.hpp"
#include "random/rng.hpp"

namespace rw {
    // Converts the internal layout to a public Layout. For each room, randomly selects one of the transformations that
    // produce the same geometry and remaps connection sockets by their segments.
    [[nodiscard]] Layout finalize(const GenLayout& layout, const Flow& flow, std::span<const RoomPrefab> prefabs,
                                  RandomStream& rng);
}
