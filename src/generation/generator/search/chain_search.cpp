#include "chain_search.hpp"

#include "generation/generator/connections/corridors.hpp"
#include "generation/generator/optimization/annealing.hpp"
#include "generation/generator/rooms/placement.hpp"

namespace rw {
    namespace {
        std::vector<int> signature(const chains::Chain& chain, const GenLayout& layout) {
            std::vector<int> key;
            key.reserve(chain.nodes.size() * 3);

            for (const uint32_t node : chain.nodes) {
                const GenRoom& room = *layout.find(node);

                key.push_back(static_cast<int>(room.variant->id));
                key.push_back(room.position.x);
                key.push_back(room.position.y);
            }

            return key;
        }
    }

    ChainSearch::ChainSearch(const chains::Chain& chain, GenLayout layout, const Flow& flow,
                             std::span<const RoomPrefab> prefabs, const VariantTable& table,
                             ConfigSpaceBuilder& builder, EnergyModel& energy_model, const GeneratorConfig& config,
                             RandomStream& rng)
        : chain_(chain), layout_(std::move(layout)), flow_(flow), prefabs_(prefabs), table_(table), builder_(builder),
          energy_model_(energy_model), config_(config), rng_(rng) {}

    std::optional<GenLayout> ChainSearch::next() {
        while (attempt_ < config_.max_attempts) {
            ++attempt_;

            auto placed = place_chain(chain_, layout_, flow_, prefabs_, table_, builder_, rng_);

            if (!placed) {
                continue;
            }

            GenLayout candidate = std::move(placed->first);

            // The cycles are annealed, and the trees remain as they were after greedy placement.
            if (chain_.kind == chains::ChainKind::Cycle) {
                candidate = anneal_chain(std::move(candidate), chain_, flow_, prefabs_, table_, builder_, energy_model_,
                                         config_.annealing, rng_);
            }

            if (energy_model_.layout_energy(candidate) > EPSILON) {
                continue;
            }

            auto with_corridors = place_corridors(chain_, candidate, builder_, config_.min_room_distance, rng_);

            if (!with_corridors) {
                continue;
            }

            if (!found_.insert(signature(chain_, *with_corridors)).second) {
                continue;
            }

            return with_corridors;
        }

        return std::nullopt;
    }
}
