#include "room_outline.hpp"

#include <godot_cpp/classes/engine.hpp>

using namespace godot;

void RWRoomOutline::_ready() {
    if (!Engine::get_singleton()->is_editor_hint()) {
        set_visible(false);
    }
}

PackedStringArray RWRoomOutline::_get_configuration_warnings() const {
    PackedStringArray warnings;

    if (get_polygon().size() < 3) {
        warnings.push_back("The outline needs at least 3 points.");
    }

    return warnings;
}
