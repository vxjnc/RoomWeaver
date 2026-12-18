#include "godot/generator_config/generator_config.hpp"

#include <chrono>

#include "godot/utils/grid.hpp"

using namespace godot;

double RWGeneratorConfig::get_limits_time_limit_seconds() const {
    return limits_.time_limit ? limits_.time_limit->count() : 0.0;
}

void RWGeneratorConfig::set_limits_time_limit_seconds(double seconds) {
    if (seconds > 0.0) {
        limits_.time_limit = std::chrono::duration<double>(seconds);
    }
    else {
        limits_.time_limit.reset();
    }
    emit_changed();
}

rw::GeneratorConfig RWGeneratorConfig::to_core() const {
    ERR_FAIL_COND_V_MSG(cell_size_ <= 0.0, config_, "RWGeneratorConfig: grid_cell_size must be greater than zero.");

    const auto to_grid = [this](double pixels, const char* name) {
        if (!rw::gd::on_grid(pixels, cell_size_)) {
            WARN_PRINT(vformat("RWGeneratorConfig: %s (%s px) is not a whole number of cells (cell size %s px) and "
                               "was rounded.",
                               name, pixels, cell_size_));
        }
        return rw::gd::to_cell(pixels, cell_size_);
    };

    rw::GeneratorConfig result = config_;
    result.min_corridor_length = to_grid(corridor_min_length_, "corridor_min_length");
    result.max_corridor_length = to_grid(corridor_max_length_, "corridor_max_length");
    result.corridor_width = to_grid(corridor_width_, "corridor_width");
    result.min_room_distance = to_grid(room_min_distance_, "room_min_distance");
    return result;
}

void RWGeneratorConfig::_bind_methods() {
    ADD_GROUP("Grid", "grid_");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, grid_cell_size, PROPERTY_HINT_RANGE,
                     "0.001,10000,0.001,or_greater,suffix:px");

    ADD_GROUP("Corridor", "corridor_");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, corridor_min_length, PROPERTY_HINT_RANGE,
                     "0,100000,0.01,or_greater,suffix:px");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, corridor_max_length, PROPERTY_HINT_RANGE,
                     "0,100000,0.01,or_greater,suffix:px");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, corridor_width, PROPERTY_HINT_RANGE,
                     "0,100000,0.01,or_greater,suffix:px");

    ADD_GROUP("Room", "room_");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, room_min_distance, PROPERTY_HINT_RANGE,
                     "0,100000,0.01,or_greater,suffix:px");

    ADD_GROUP("Search", "search_");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::INT, search_max_tree_size, PROPERTY_HINT_RANGE, "1,100,1,or_greater");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::INT, search_max_attempts, PROPERTY_HINT_RANGE, "1,1000,1,or_greater");

    ADD_GROUP("Energy", "energy_");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, energy_overlap, PROPERTY_HINT_RANGE, "0,1000,0.01,or_greater");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, energy_connection, PROPERTY_HINT_RANGE,
                     "0,1000,0.01,or_greater");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, energy_distance, PROPERTY_HINT_RANGE, "0,1000,0.01,or_greater");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, energy_unreachable, PROPERTY_HINT_RANGE,
                     "0,1000,0.01,or_greater");

    ADD_GROUP("Annealing", "annealing_");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::INT, annealing_iterations, PROPERTY_HINT_RANGE,
                     "1,1000000,1,or_greater");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, annealing_t_start, PROPERTY_HINT_RANGE,
                     "0,1000,0.001,or_greater");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, annealing_t_end, PROPERTY_HINT_RANGE,
                     "0,1000,0.001,or_greater");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, annealing_shape_change_probability, PROPERTY_HINT_RANGE,
                     "0,1,0.01");

    ADD_GROUP("Limits", "limits_");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::INT, limits_max_iterations, PROPERTY_HINT_RANGE,
                     "1,100000000,1,or_greater");
    RW_BIND_PROPERTY(RWGeneratorConfig, Variant::FLOAT, limits_time_limit_seconds, PROPERTY_HINT_RANGE,
                     "0,3600,0.1,or_greater,suffix:s");
}
