#pragma once

#include <godot_cpp/classes/polygon2d.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

// Room outline. Edit the vertices with the standard Polygon2D tools; hidden at runtime.
class RWRoomOutline : public godot::Polygon2D {
    GDCLASS(RWRoomOutline, godot::Polygon2D)

public:
    void _ready() override;
    godot::PackedStringArray _get_configuration_warnings() const override;

protected:
    static void _bind_methods() {}
};
