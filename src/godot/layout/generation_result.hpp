#pragma once

#include <cstdint>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/resource.hpp>

#include "generation/generator/search/search.hpp"
#include "godot/layout/layout.hpp"
#include "godot/utils/enum_type.hpp"
#include "godot/utils/property_utils.hpp"

namespace rw::gd {
    template <> struct EnumInfo<rw::StopReason> {
        static constexpr const char* name = "RWGenerationResult::StopReason";
    };
}

// The outcome of RWGenerator.generate(). The layout is null if no layout was found within the limits.
class RWGenerationResult : public godot::Resource {
    GDCLASS(RWGenerationResult, godot::Resource)

public:
    RW_ACCESSORS(godot::Ref<RWLayout>, layout)

    // The seed the run used; the same seed, config, prefabs and flow reproduce the same layout.
    RW_ACCESSORS(int64_t, seed)

    // Search iterations spent (all attempts together).
    RW_ACCESSORS(int64_t, iterations)

    rw::gd::Enum<rw::StopReason> get_stop_reason() const { return stop_reason_; }
    void set_stop_reason(rw::gd::Enum<rw::StopReason> value) { stop_reason_ = value; }

    bool is_success() const { return layout_.is_valid(); }

protected:
    static void _bind_methods();

private:
    rw::StopReason stop_reason_{};
};
