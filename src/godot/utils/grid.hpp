#pragma once

#include <cmath>

#include <glm/vec2.hpp>
#include <godot_cpp/variant/vector2.hpp>

// Conversion from scene units (pixels) to grid cells. The core works in whole cells; every conversion in the addon
// goes through these functions, so they all round and report the same way.
namespace rw::gd {
    // How far from a whole number of cells a value may be before it counts as off the grid, in cells.
    inline constexpr double GRID_TOLERANCE = 0.001;

    // The nearest cell.
    [[nodiscard]] inline int to_cell(double value, double cell_size) {
        return static_cast<int>(std::lround(value / cell_size));
    }

    [[nodiscard]] inline glm::ivec2 to_cell(godot::Vector2 point, double cell_size) {
        return {to_cell(point.x, cell_size), to_cell(point.y, cell_size)};
    }

    // Whether the value is (almost) a whole number of cells; if not, to_cell() moves it.
    [[nodiscard]] inline bool on_grid(double value, double cell_size) {
        const double cells = value / cell_size;
        return std::abs(cells - std::round(cells)) <= GRID_TOLERANCE;
    }

    [[nodiscard]] inline bool on_grid(godot::Vector2 point, double cell_size) {
        return on_grid(point.x, cell_size) && on_grid(point.y, cell_size);
    }
}
