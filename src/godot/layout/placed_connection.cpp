#include "placed_connection.hpp"

using namespace godot;

void RWPlacedConnection::_bind_methods() {
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::INT, room_a_id);
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::INT, socket_a_id);
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::INT, room_b_id);
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::INT, socket_b_id);
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::INT, corridor_length);
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::VECTOR2I, door_a_start);
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::VECTOR2I, door_a_end);
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::VECTOR2I, door_b_start);
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::VECTOR2I, door_b_end);
    RW_BIND_READONLY_PROPERTY(RWPlacedConnection, Variant::PACKED_VECTOR2_ARRAY, outline);
}
