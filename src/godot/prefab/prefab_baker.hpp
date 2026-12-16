#pragma once

#include <cstdint>

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "godot/prefab/room_prefab.hpp"

// Turns room scenes (RWRoomInfo + RWRoomOutline + RWRoomSocket nodes) into RWRoomPrefab resources.
class RWPrefabBaker : public godot::Object {
    GDCLASS(RWPrefabBaker, godot::Object)

public:
    // Returns null (and reports the error) if the scene is invalid.
    static godot::Ref<RWRoomPrefab> bake(const godot::Ref<godot::PackedScene>& scene, int64_t id);

    // Prefab ids equal scene indices. Returns an empty array (and reports the index) if any scene fails.
    static godot::TypedArray<RWRoomPrefab> bake_all(const godot::TypedArray<godot::PackedScene>& scenes);

protected:
    static void _bind_methods();
};
