#include "placed_room.hpp"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/error_macros.hpp>

#include "godot/utils/enum_utils.hpp"

using namespace godot;

Transform2D RWPlacedRoom::get_node_transform() const {
    // Same matrices as ROTATIONS_MATRICES in the core: (x', y') = (a*x + b*y, d*x + e*y).
    int a = 1, b = 0, d = 0, e = 1;
    switch (((rotation_degrees_ % 360) + 360) % 360) {
    case 0:
        break;
    case 90:
        a = 0, b = -1, d = 1, e = 0;
        break;
    case 180:
        a = -1, b = 0, d = 0, e = -1;
        break;
    case 270:
        a = 0, b = 1, d = -1, e = 0;
        break;
    default:
        ERR_FAIL_V_MSG(Transform2D(),
                       vformat("RWPlacedRoom: rotation_degrees %d is not a multiple of 90.", rotation_degrees_));
    }

    // Mirror comes first, so it flips the first column of the rotation.
    const double mirror = mirrored_x_ ? -1.0 : 1.0;
    const Vector2 x_axis(a * mirror, d * mirror);
    const Vector2 y_axis(b, e);

    return Transform2D(x_axis, y_axis, Vector2(scene_origin_) * cell_size_);
}

PackedVector2Array RWPlacedRoom::get_socket_segment(int64_t socket_id) const {
    for (int64_t i = 0; i < socket_ids_.size(); ++i) {
        if (socket_ids_[i] == socket_id) {
            ERR_FAIL_COND_V_MSG(2 * i + 1 >= socket_points_.size(), PackedVector2Array(),
                                "RWPlacedRoom: socket_points does not match socket_ids.");

            PackedVector2Array segment;
            segment.push_back(socket_points_[2 * i]);
            segment.push_back(socket_points_[2 * i + 1]);
            return segment;
        }
    }

    ERR_FAIL_V_MSG(PackedVector2Array(), vformat("RWPlacedRoom: room %d has no socket %d.", node_id_, socket_id));
}

void RWPlacedRoom::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_node_transform"), &RWPlacedRoom::get_node_transform);
    ClassDB::bind_method(D_METHOD("get_socket_segment", "socket_id"), &RWPlacedRoom::get_socket_segment);

    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::INT, node_id);
    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::INT, prefab_id);
    RW_BIND_PROPERTY(RWPlacedRoom, Variant::INT, role, PROPERTY_HINT_ENUM, rw::gd::enum_hint<rw::RoomRole>(),
                     RW_READ_ONLY_USAGE);
    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::VECTOR2I, position);
    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::RECT2I, bounds);
    RW_BIND_PROPERTY(RWPlacedRoom, Variant::INT, rotation_degrees, PROPERTY_HINT_ENUM, "0:0,90:90,180:180,270:270",
                     RW_READ_ONLY_USAGE);
    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::BOOL, mirrored_x);
    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::VECTOR2I, scene_origin);
    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::FLOAT, cell_size);
    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::PACKED_VECTOR2_ARRAY, world_outline);
    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::PACKED_INT64_ARRAY, socket_ids);
    RW_BIND_READONLY_PROPERTY(RWPlacedRoom, Variant::PACKED_VECTOR2_ARRAY, socket_points);
}
