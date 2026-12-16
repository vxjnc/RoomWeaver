#include "room_socket.hpp"

#include <godot_cpp/classes/engine.hpp>

using namespace godot;

void RWRoomSocket::_ready() {
    if (!Engine::get_singleton()->is_editor_hint()) {
        set_visible(false);
    }
}

PackedStringArray RWRoomSocket::_get_configuration_warnings() const {
    PackedStringArray warnings;

    if (get_point_count() != 2) {
        warnings.push_back("A socket must have exactly 2 points.");
    }

    return warnings;
}
