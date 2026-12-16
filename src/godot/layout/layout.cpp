#include "layout.hpp"

using namespace godot;

Ref<RWPlacedRoom> RWLayout::get_room(int64_t node_id) const {
    for (int64_t i = 0; i < rooms_.size(); ++i) {
        const Ref<RWPlacedRoom> room = rooms_[i];
        if (room.is_valid() && room->get_node_id() == node_id) {
            return room;
        }
    }
    return Ref<RWPlacedRoom>();
}

TypedArray<RWPlacedRoom> RWLayout::get_rooms_by_role(rw::gd::Enum<rw::RoomRole> role) const {
    TypedArray<RWPlacedRoom> result;
    for (int64_t i = 0; i < rooms_.size(); ++i) {
        const Ref<RWPlacedRoom> room = rooms_[i];
        if (room.is_valid() && static_cast<rw::RoomRole>(room->get_role()) == static_cast<rw::RoomRole>(role)) {
            result.push_back(room);
        }
    }
    return result;
}

TypedArray<RWPlacedConnection> RWLayout::get_connections_of(int64_t node_id) const {
    TypedArray<RWPlacedConnection> result;
    for (int64_t i = 0; i < connections_.size(); ++i) {
        const Ref<RWPlacedConnection> connection = connections_[i];
        if (connection.is_valid() &&
            (connection->get_room_a_id() == node_id || connection->get_room_b_id() == node_id)) {
            result.push_back(connection);
        }
    }
    return result;
}

void RWLayout::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_room", "node_id"), &RWLayout::get_room);
    ClassDB::bind_method(D_METHOD("get_rooms_by_role", "role"), &RWLayout::get_rooms_by_role);
    ClassDB::bind_method(D_METHOD("get_connections_of", "node_id"), &RWLayout::get_connections_of);

    RW_BIND_PROPERTY(RWLayout, Variant::ARRAY, rooms, PROPERTY_HINT_ARRAY_TYPE, "RWPlacedRoom", RW_READ_ONLY_USAGE);
    RW_BIND_PROPERTY(RWLayout, Variant::ARRAY, connections, PROPERTY_HINT_ARRAY_TYPE, "RWPlacedConnection",
                     RW_READ_ONLY_USAGE);
    RW_BIND_READONLY_PROPERTY(RWLayout, Variant::RECT2I, bounds);
    RW_BIND_READONLY_PROPERTY(RWLayout, Variant::FLOAT, cell_size);
}
