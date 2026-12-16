#pragma once

#include <cstdint>
#include <limits>

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include "godot/utils/property_utils.hpp"

namespace rw::gd {
    // Prefab and socket ids are uint32_t in the core.
    inline constexpr int64_t MAX_CORE_ID = std::numeric_limits<uint32_t>::max();
}

// A door socket of a room prefab: a segment lying on the room outline (room-local grid coordinates).
class RWSocketPrefab : public godot::Resource {
    GDCLASS(RWSocketPrefab, godot::Resource)

public:
    RW_ACCESSORS(int64_t, id)
    RW_ACCESSORS(godot::Vector2i, start)
    RW_ACCESSORS(godot::Vector2i, end)

protected:
    static void _bind_methods();
};
