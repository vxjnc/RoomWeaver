#pragma once

#include <UTL/assertion.hpp>

namespace rw {
    struct EnergyWeights {
        double overlap = 1.0;
        double connection = 1.0;
        double distance = 1.0;

        // Penalty distance for a connection with no valid offset.
        double unreachable = 50.0;
    };

    struct AnnealingParams {
        int iterations = 1000;
        double t_start = 5.0;
        double t_end = 0.05;

        // Probability of choosing the "change variant" move (otherwise, "shift").
        double shape_change_probability = 0.4;
    };

    struct GeneratorConfig {
        int min_corridor_length = 1;
        int max_corridor_length = 2;
        int corridor_width = 1;

        int max_tree_size = 3;
        int min_room_distance = 1;

        EnergyWeights weights{};
        AnnealingParams annealing{};

        int max_attempts = 10;

        void validate() const {
            ASSERT(min_room_distance >= 0, "min_room_distance must be non-negative");
            ASSERT(min_room_distance <= min_corridor_length, "min_room_distance must not exceed min_corridor_length");
        }
    };
}
