#pragma once

#include <cstdint>

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/packed_int64_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include "generation/models/room/room_role.hpp"
#include "godot/flow/flow_node.hpp" // IWYU pragma: keep (EnumInfo<rw::RoomRole>)
#include "godot/utils/enum_type.hpp"
#include "godot/utils/property_utils.hpp"

// A room in a generated layout. All coordinates are in scene units (pixels), in world space, unless stated otherwise.
class RWPlacedRoom : public godot::Resource {
    GDCLASS(RWPlacedRoom, godot::Resource)

public:
    // Flow node id and the prefab chosen for it.
    RW_ACCESSORS(int64_t, node_id)
    RW_ACCESSORS(int64_t, prefab_id)

    rw::gd::Enum<rw::RoomRole> get_role() const { return role_; }
    void set_role(rw::gd::Enum<rw::RoomRole> value) { role_ = value; }

    // Bottom-left corner of the room's bounding box.
    RW_ACCESSORS(godot::Vector2, position)
    RW_ACCESSORS(godot::Rect2, bounds)

    // The transform of the prefab: mirror along X first, then rotate. rotation_degrees is 0, 90, 180 or 270.
    RW_ACCESSORS(int64_t, rotation_degrees)
    RW_ACCESSORS(bool, mirrored_x)

    // Where the origin of the prefab scene lands. Used by get_node_transform().
    RW_ACCESSORS(godot::Vector2, scene_origin)

    RW_ACCESSORS(godot::PackedVector2Array, world_outline)

    // Socket segments in world space: socket_points holds start and end of each socket, in the order of socket_ids.
    RW_ACCESSORS(godot::PackedInt64Array, socket_ids)
    RW_ACCESSORS(godot::PackedVector2Array, socket_points)

    // Transform for the instantiated prefab scene.
    godot::Transform2D get_node_transform() const;

    // Start and end of the socket in world space (an empty array if there is no such socket).
    godot::PackedVector2Array get_socket_segment(int64_t socket_id) const;

protected:
    static void _bind_methods();

private:
    rw::RoomRole role_{};
};
