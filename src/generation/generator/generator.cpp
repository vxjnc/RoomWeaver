#include "generator.hpp"

#include "generation/generator/layout/finalize.hpp"

namespace rw {
    Generator::Generator(std::vector<RoomPrefab> prefabs, const GeneratorConfig& config)
        : prefabs_(std::move(prefabs)), config_(config), table_(prefabs_),
          builder_(config.min_corridor_length, config.max_corridor_length, config.corridor_width) {}

    GenerationResult Generator::generate(const Flow& flow, RandomStream& rng, const SearchLimits& limits) {
        auto found = search(flow, prefabs_, table_, builder_, rng, config_, limits);

        if (!found.layout) {
            return {std::nullopt, found.iterations, found.reason};
        }

        return {finalize(*found.layout, flow, prefabs_, rng), found.iterations, found.reason};
    }
}
