#include "generation_result.hpp"

#include "godot/utils/enum_utils.hpp"

using namespace godot;

void RWGenerationResult::_bind_methods() {
    rw::gd::bind_enum<rw::StopReason>(get_class_static(), "StopReason");

    ClassDB::bind_method(D_METHOD("is_success"), &RWGenerationResult::is_success);

    RW_BIND_PROPERTY(RWGenerationResult, Variant::OBJECT, layout, PROPERTY_HINT_RESOURCE_TYPE, "RWLayout",
                     RW_READ_ONLY_USAGE);
    RW_BIND_READONLY_PROPERTY(RWGenerationResult, Variant::INT, seed);
    RW_BIND_READONLY_PROPERTY(RWGenerationResult, Variant::INT, iterations);
    RW_BIND_PROPERTY(RWGenerationResult, Variant::INT, stop_reason, PROPERTY_HINT_ENUM,
                     rw::gd::enum_hint<rw::StopReason>(), RW_READ_ONLY_USAGE);
}
