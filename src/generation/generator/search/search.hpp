#pragma once

#include <chrono>
#include <functional>
#include <optional>
#include <span>

#include "generation/generator/config.hpp"
#include "generation/generator/connections/config_space.hpp"
#include "generation/generator/layout/layout_state.hpp"
#include "generation/generator/rooms/variants.hpp"
#include "generation/models/flow/flow.hpp"
#include "generation/models/room/prefab.hpp"
#include "random/rng.hpp"

namespace rw {
    struct SearchLimits {
        // Iteration = one next() in ChainSearch of any level.
        int max_iterations = 10000;

        std::optional<std::chrono::duration<double>> time_limit = std::nullopt;

        // Called between iterations; true stops the search.
        std::function<bool()> should_cancel = nullptr;
    };

    enum class StopReason {
        Found,
        IterationLimit,
        TimeLimit,
        Cancelled,
    };

    struct SearchResult {
        std::optional<GenLayout> layout;
        int iterations;
        StopReason reason;
    };

    // Depth‑first search along chains with backtracking. When the root is exhausted, it starts over.
    // table and builder are created externally and can be reused between runs with the same prefabs and corridor
    // parameters.
    [[nodiscard]] SearchResult search(const Flow& flow, std::span<const RoomPrefab> prefabs, const VariantTable& table,
                                      ConfigSpaceBuilder& builder, RandomStream& rng, const GeneratorConfig& config,
                                      const SearchLimits& limits);
}
