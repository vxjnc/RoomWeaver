#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

#include "generation/models/room/room_role.hpp"
#include "generation/models/room/transform.hpp"
#include "godot/flow/flow_node.hpp"     // IWYU pragma: keep (EnumInfo<rw::RoomRole>)
#include "godot/prefab/room_prefab.hpp" // IWYU pragma: keep (EnumInfo<rw::RoomTransform>)
#include "godot/utils/enum_type.hpp"

// Marks a scene as a room prefab and carries its settings. Can be placed anywhere in the scene,
// the scene root can be of any class. RWPrefabBaker expects exactly one per scene.
class RWRoomInfo : public godot::Node {
    GDCLASS(RWRoomInfo, godot::Node)

public:
    rw::gd::Enum<rw::RoomRole> get_role() const { return role_; }
    void set_role(rw::gd::Enum<rw::RoomRole> value) {
        role_ = value;
        update_configuration_warnings();
    }

    rw::gd::Flags<rw::RoomTransform> get_support_transformations() const { return support_transformations_; }
    void set_support_transformations(rw::gd::Flags<rw::RoomTransform> value) {
        support_transformations_ = value;
        update_configuration_warnings();
    }

    // Size of one grid cell in scene units (pixels). Outline and socket points are divided by it.
    double get_cell_size() const { return cell_size_; }
    void set_cell_size(double value) {
        cell_size_ = value;
        update_configuration_warnings();
    }

    godot::PackedStringArray _get_configuration_warnings() const override;

protected:
    static void _bind_methods();

private:
    rw::RoomRole role_{};
    rw::RoomTransform support_transformations_ = rw::ALL_TRANSFORMS;
    double cell_size_ = 1.0;
};
