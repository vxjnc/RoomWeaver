#pragma once

#include <godot_cpp/classes/resource.hpp>

#include "generation/generator/config.hpp"
#include "generation/generator/search/search.hpp"
#include "godot/utils/property_utils.hpp"

// Generator parameters. Distances are in scene units (pixels); the generator converts them to grid cells with
// grid_cell_size. The other defaults come from the core structs.
class RWGeneratorConfig : public godot::Resource {
    GDCLASS(RWGeneratorConfig, godot::Resource)

public:
    // Grid: the size of one cell, in pixels.
    RW_FIELD_ACCESSORS(double, grid_cell_size, cell_size_)

    // Corridor, in pixels
    RW_FIELD_ACCESSORS(double, corridor_min_length, corridor_min_length_)
    RW_FIELD_ACCESSORS(double, corridor_max_length, corridor_max_length_)
    RW_FIELD_ACCESSORS(double, corridor_width, corridor_width_)

    // Room, in pixels
    RW_FIELD_ACCESSORS(double, room_min_distance, room_min_distance_)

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

    // The core config with the distances converted to cells (rounded to the nearest cell; a value that is not a whole
    // number of cells is reported).
    [[nodiscard]] rw::GeneratorConfig to_core() const;

    [[nodiscard]] const rw::SearchLimits& core_limits() const { return limits_; }

protected:
    static void _bind_methods();

private:
    // Everything except the grid-dependent distances.
    rw::GeneratorConfig config_{};
    rw::SearchLimits limits_{};

    // The distances start as the core defaults, read as pixels.
    double cell_size_ = 1.0;
    double corridor_min_length_ = config_.min_corridor_length;
    double corridor_max_length_ = config_.max_corridor_length;
    double corridor_width_ = config_.corridor_width;
    double room_min_distance_ = config_.min_room_distance;
};
