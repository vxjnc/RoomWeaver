#pragma once

#include <godot_cpp/classes/line2d.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

// Door socket: a segment (exactly two points) lying on a room outline edge; hidden at runtime.
class RWRoomSocket : public godot::Line2D {
    GDCLASS(RWRoomSocket, godot::Line2D)

public:
    void _ready() override;
    godot::PackedStringArray _get_configuration_warnings() const override;

protected:
    static void _bind_methods() {}
};
