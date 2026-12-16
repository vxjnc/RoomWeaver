#pragma once

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "generation/generator/generator.hpp"
#include "generation/models/layout/layout.hpp"
#include "generation/models/room/prefab.hpp"
#include "godot/flow/flow.hpp"
#include "godot/generator_config/generator_config.hpp"
#include "godot/layout/generation_result.hpp"
#include "godot/layout/layout.hpp"
#include "godot/prefab/room_prefab.hpp"

// Generates layouts for a Flow from a set of room prefabs.
//
// The expensive part (room variants and the configuration space cache) is built on the first generate() and reused
// afterwards. It is reset automatically when `config` changes or `prefabs` is assigned. If you edit a prefab resource
// that is already assigned, call reset_cache().
class RWGenerator : public godot::RefCounted {
    GDCLASS(RWGenerator, godot::RefCounted)

public:
    RWGenerator();
    ~RWGenerator() override;

    godot::Ref<RWGeneratorConfig> get_config() const { return config_; }
    void set_config(godot::Ref<RWGeneratorConfig> value);

    godot::TypedArray<RWRoomPrefab> get_prefabs() const { return prefabs_; }
    void set_prefabs(godot::TypedArray<RWRoomPrefab> value);

    // Returns null (and reports the error) if the configuration, prefabs or flow are invalid.
    // Otherwise returns a result; its layout is null if nothing was found within the limits.
    godot::Ref<RWGenerationResult> generate(const godot::Ref<RWFlow>& flow, int64_t seed);

    void reset_cache();

protected:
    static void _bind_methods();

private:
    [[nodiscard]] bool build_generator();
    [[nodiscard]] godot::Ref<RWLayout> convert_layout(const rw::Layout& layout) const;
    void disconnect_config();

    godot::Ref<RWGeneratorConfig> config_;
    godot::TypedArray<RWRoomPrefab> prefabs_;
    godot::Callable on_config_changed_;

    // Built lazily; reset by reset_cache().
    std::unique_ptr<rw::Generator> generator_;
    std::vector<rw::RoomPrefab> core_prefabs_;
    std::unordered_map<uint32_t, size_t> prefab_index_; // prefab id -> index in core_prefabs_
    double cell_size_ = 1.0;
};
