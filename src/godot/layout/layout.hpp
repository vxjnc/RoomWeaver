#pragma once

#include <cstdint>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "generation/models/room/room_role.hpp"
#include "godot/flow/flow_node.hpp" // IWYU pragma: keep (EnumInfo<rw::RoomRole>)
#include "godot/layout/placed_connection.hpp"
#include "godot/layout/placed_room.hpp"
#include "godot/utils/enum_type.hpp"
#include "godot/utils/property_utils.hpp"

// A generated dungeon: rooms and the corridors between them. Coordinates are in scene units (pixels).
class RWLayout : public godot::Resource {
    GDCLASS(RWLayout, godot::Resource)

public:
    RW_ACCESSORS(godot::TypedArray<RWPlacedRoom>, rooms)
    RW_ACCESSORS(godot::TypedArray<RWPlacedConnection>, connections)

    // Bounding box of all rooms and corridors, in scene units.
    RW_ACCESSORS(godot::Rect2, bounds)

    // Size of one grid cell in scene units
    double get_cell_size() const { return cell_size_; }
    void set_cell_size(double value) { cell_size_ = value; }

    // The room of the flow node, or null if there is none.
    godot::Ref<RWPlacedRoom> get_room(int64_t node_id) const;

    godot::TypedArray<RWPlacedRoom> get_rooms_by_role(rw::gd::Enum<rw::RoomRole> role) const;

    // Corridors that start or end in the room of the flow node.
    godot::TypedArray<RWPlacedConnection> get_connections_of(int64_t node_id) const;

protected:
    static void _bind_methods();

private:
    double cell_size_ = 1.0;
};
