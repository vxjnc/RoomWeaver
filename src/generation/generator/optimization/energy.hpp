#pragma once

#include <span>

#include "generation/generator/config.hpp"
#include "generation/generator/connections/config_space.hpp"
#include "generation/generator/layout/layout_state.hpp"
#include "generation/models/flow/flow.hpp"

namespace rw {
    inline constexpr double EPSILON = 1e-9;

    class EnergyModel {
    public:
        EnergyModel(const Flow::BoostGraph& graph, ConfigSpaceBuilder& builder, int min_room_distance,
                    EnergyWeights weights);

        // Terms involving the room (for incremental evaluation).
        [[nodiscard]] double room_energy(const GenLayout& layout, uint32_t node);

        [[nodiscard]] double layout_energy(const GenLayout& layout);

    private:
        [[nodiscard]] double pair_energy(const GenRoom& a, const GenRoom& b,
                                         std::span<const GenConnection> connections);
        [[nodiscard]] double connection_distance(const GenRoom& a, const GenRoom& b);

        const Flow::BoostGraph& graph_;
        ConfigSpaceBuilder& builder_;
        int min_room_distance_;
        EnergyWeights weights_;
    };
}
