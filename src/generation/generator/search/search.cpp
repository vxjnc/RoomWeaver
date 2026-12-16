#include "search.hpp"

#include <vector>

#include "generation/generator/chains/decomposition.hpp"
#include "generation/generator/optimization/energy.hpp"
#include "generation/generator/search/chain_search.hpp"

namespace rw {
    SearchResult search(const Flow& flow, std::span<const RoomPrefab> prefabs, const VariantTable& table,
                        ConfigSpaceBuilder& builder, RandomStream& rng, const GeneratorConfig& config,
                        const SearchLimits& limits) {
        config.validate();

        const auto plan = chains::decompose(flow, rng, config.max_tree_size);
        EnergyModel energy_model(flow.graph, builder, config.min_room_distance, config.weights);

        const auto started = std::chrono::steady_clock::now();
        int iterations = 0;

        while (true) {
            std::vector<ChainSearch> stack;
            stack.emplace_back(plan[0], GenLayout{}, flow, prefabs, table, builder, energy_model, config, rng);

            while (!stack.empty()) {
                if (iterations >= limits.max_iterations) {
                    return {std::nullopt, iterations, StopReason::IterationLimit};
                }

                if (limits.time_limit && std::chrono::steady_clock::now() - started >= *limits.time_limit) {
                    return {std::nullopt, iterations, StopReason::TimeLimit};
                }

                if (limits.should_cancel && limits.should_cancel()) {
                    return {std::nullopt, iterations, StopReason::Cancelled};
                }

                ++iterations;

                auto layout = stack.back().next();

                if (!layout) {
                    stack.pop_back();
                    continue;
                }

                if (stack.size() == plan.size()) {
                    return {std::move(layout), iterations, StopReason::Found};
                }

                stack.emplace_back(plan[stack.size()], std::move(*layout), flow, prefabs, table, builder, energy_model,
                                   config, rng);
            }
        }
    }
}
