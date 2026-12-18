#pragma once

#include <cstdint>

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include "godot/utils/property_utils.hpp"

// A corridor between two rooms of a generated layout. All coordinates are in scene units (pixels), in world space.
class RWPlacedConnection : public godot::Resource {
    GDCLASS(RWPlacedConnection, godot::Resource)

public:
    // Flow node ids and the sockets used on each room.
    RW_ACCESSORS(int64_t, room_a_id)
    RW_ACCESSORS(int64_t, socket_a_id)
    RW_ACCESSORS(int64_t, room_b_id)
    RW_ACCESSORS(int64_t, socket_b_id)

    // Length in grid cells (multiply by the layout's cell_size for pixels).
    RW_ACCESSORS(int64_t, corridor_length)

    // Door openings: segments on the outlines of room A and room B.
    RW_ACCESSORS(godot::Vector2, door_a_start)
    RW_ACCESSORS(godot::Vector2, door_a_end)
    RW_ACCESSORS(godot::Vector2, door_b_start)
    RW_ACCESSORS(godot::Vector2, door_b_end)

    // Corners of the corridor rectangle.
    RW_ACCESSORS(godot::PackedVector2Array, outline)

protected:
    static void _bind_methods();
};
