#pragma once

#include <godot_cpp/classes/resource.hpp>

#include "generation/generator/config.hpp"
#include "generation/generator/search/search.hpp"
#include "godot/utils/property_utils.hpp"

// Generator parameters.
class RWGeneratorConfig : public godot::Resource {
    GDCLASS(RWGeneratorConfig, godot::Resource)

public:
    // Corridor
    RW_FIELD_ACCESSORS(int, corridor_min_length, config_.min_corridor_length)
    RW_FIELD_ACCESSORS(int, corridor_max_length, config_.max_corridor_length)
    RW_FIELD_ACCESSORS(int, corridor_width, config_.corridor_width)

    // Room
    RW_FIELD_ACCESSORS(int, room_min_distance, config_.min_room_distance)

    // Search
    RW_FIELD_ACCESSORS(int, search_max_tree_size, config_.max_tree_size)
    RW_FIELD_ACCESSORS(int, search_max_attempts, config_.max_attempts)

    // Energy
    RW_FIELD_ACCESSORS(double, energy_overlap, config_.weights.overlap)
    RW_FIELD_ACCESSORS(double, energy_connection, config_.weights.connection)
    RW_FIELD_ACCESSORS(double, energy_distance, config_.weights.distance)
    RW_FIELD_ACCESSORS(double, energy_unreachable, config_.weights.unreachable)

    // Annealing
    RW_FIELD_ACCESSORS(int, annealing_iterations, config_.annealing.iterations)
    RW_FIELD_ACCESSORS(double, annealing_t_start, config_.annealing.t_start)
    RW_FIELD_ACCESSORS(double, annealing_t_end, config_.annealing.t_end)
    RW_FIELD_ACCESSORS(double, annealing_shape_change_probability, config_.annealing.shape_change_probability)

    // Limits
    RW_FIELD_ACCESSORS(int, limits_max_iterations, limits_.max_iterations)

    // 0 means no time limit.
    double get_limits_time_limit_seconds() const;
    void set_limits_time_limit_seconds(double seconds);

    [[nodiscard]] const rw::GeneratorConfig& core_config() const { return config_; }
    [[nodiscard]] const rw::SearchLimits& core_limits() const { return limits_; }

protected:
    static void _bind_methods();

private:
    rw::GeneratorConfig config_{};
    rw::SearchLimits limits_{};
};
