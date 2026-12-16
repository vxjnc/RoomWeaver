#pragma once

#include <optional>
#include <set>
#include <span>
#include <vector>

#include "generation/generator/chains/decomposition.hpp"
#include "generation/generator/config.hpp"
#include "generation/generator/connections/config_space.hpp"
#include "generation/generator/layout/layout_state.hpp"
#include "generation/generator/optimization/energy.hpp"
#include "generation/generator/rooms/variants.hpp"
#include "generation/models/flow/flow.hpp"
#include "generation/models/room/prefab.hpp"
#include "random/rng.hpp"

namespace rw {
    // Valid (energy 0, with corridors) and dissimilar to each other continuation layouts for a single chain.
    // Each call to next() makes attempts until it finds a new layout.
    class ChainSearch {
    public:
        ChainSearch(const chains::Chain& chain, GenLayout layout, const Flow& flow, std::span<const RoomPrefab> prefabs,
                    const VariantTable& table, ConfigSpaceBuilder& builder, EnergyModel& energy_model,
                    const GeneratorConfig& config, RandomStream& rng);

        // std::nullopt when attempts are exhausted.
        [[nodiscard]] std::optional<GenLayout> next();

    private:
        const chains::Chain& chain_;
        GenLayout layout_;
        const Flow& flow_;
        std::span<const RoomPrefab> prefabs_;
        const VariantTable& table_;
        ConfigSpaceBuilder& builder_;
        EnergyModel& energy_model_;
        const GeneratorConfig& config_;
        RandomStream& rng_;

        int attempt_ = 0;

        // Signatures of the already assigned layouts: (variant ID, position) for chain nodes.
        std::set<std::vector<int>> found_;
    };
}
