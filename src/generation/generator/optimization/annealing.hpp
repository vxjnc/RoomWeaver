#pragma once

#include <span>

#include "generation/generator/chains/decomposition.hpp"
#include "generation/generator/config.hpp"
#include "generation/generator/layout/layout_state.hpp"
#include "generation/generator/optimization/energy.hpp"
#include "generation/generator/rooms/variants.hpp"
#include "generation/models/flow/flow.hpp"
#include "generation/models/room/prefab.hpp"
#include "random/rng.hpp"

namespace rw {
    // Anneals the chain nodes. Returns the best layout found (stops immediately if energy reaches zero).
    [[nodiscard]] GenLayout anneal_chain(GenLayout layout, const chains::Chain& chain, const Flow& flow,
                                         std::span<const RoomPrefab> prefabs, const VariantTable& table,
                                         ConfigSpaceBuilder& builder, EnergyModel& energy_model,
                                         const AnnealingParams& params, RandomStream& rng);
}
