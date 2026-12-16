#pragma once

#include <optional>
#include <vector>

#include "generation/generator/config.hpp"
#include "generation/generator/connections/config_space.hpp"
#include "generation/generator/rooms/variants.hpp"
#include "generation/generator/search/search.hpp"
#include "generation/models/flow/flow.hpp"
#include "generation/models/layout/layout.hpp"
#include "generation/models/room/prefab.hpp"
#include "random/rng.hpp"

namespace rw {
    struct GenerationResult {
        std::optional<Layout> layout;
        int iterations;
        StopReason reason;
    };

    // Owns prefabs, the variant table, and the configuration space cache.
    // A single instance can be used across multiple Flows and runs.
    class Generator {
    public:
        Generator(std::vector<RoomPrefab> prefabs, const GeneratorConfig& config);

        [[nodiscard]] GenerationResult generate(const Flow& flow, RandomStream& rng, const SearchLimits& limits);

    private:
        std::vector<RoomPrefab> prefabs_;
        GeneratorConfig config_;
        VariantTable table_;
        ConfigSpaceBuilder builder_;
    };
}
