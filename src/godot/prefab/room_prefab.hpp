#pragma once

#include <cstdint>
#include <optional>

#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include "generation/models/room/prefab.hpp"
#include "generation/models/room/room_role.hpp"
#include "generation/models/room/transform.hpp"
#include "godot/flow/flow_node.hpp" // IWYU pragma: keep (EnumInfo<rw::RoomRole>)
#include "godot/prefab/socket_prefab.hpp"
#include "godot/utils/enum_type.hpp"
#include "godot/utils/property_utils.hpp"

namespace rw::gd {
    template <> struct EnumInfo<rw::RoomTransform> {
        static constexpr const char* name = "RWRoomPrefab::RoomTransform";
    };
}

// A room template: outline and sockets in the room's own coordinates, in scene units (pixels).
// Usually produced by RWPrefabBaker.
class RWRoomPrefab : public godot::Resource {
    GDCLASS(RWRoomPrefab, godot::Resource)

public:
    RW_ACCESSORS(int64_t, id)

    rw::gd::Enum<rw::RoomRole> get_role() const { return role_; }
    void set_role(rw::gd::Enum<rw::RoomRole> value) { role_ = value; }

    rw::gd::Flags<rw::RoomTransform> get_support_transformations() const { return support_transformations_; }
    void set_support_transformations(rw::gd::Flags<rw::RoomTransform> value) { support_transformations_ = value; }

    RW_ACCESSORS(godot::TypedArray<godot::Vector2>, outline)
    RW_ACCESSORS(godot::TypedArray<RWSocketPrefab>, sockets)

    // The scene this prefab was baked from; the user instantiates it for each placed room.
    RW_ACCESSORS(godot::Ref<godot::PackedScene>, scene)

    // Validates the prefab and builds the core one, converting points to grid cells (cell_size is in scene units).
    // Reports errors and returns nullopt if the prefab is invalid.
    [[nodiscard]] std::optional<rw::RoomPrefab> to_core(double cell_size) const;

protected:
    static void _bind_methods();

private:
    rw::RoomRole role_{};
    rw::RoomTransform support_transformations_ = rw::ALL_TRANSFORMS;
};
