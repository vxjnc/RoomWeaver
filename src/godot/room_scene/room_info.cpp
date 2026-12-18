#include "room_info.hpp"

#include <utility>

#include "godot/utils/property_utils.hpp"

using namespace godot;

PackedStringArray RWRoomInfo::_get_configuration_warnings() const {
    PackedStringArray warnings;

    if ((std::to_underlying(support_transformations_) & std::to_underlying(rw::ROTATIONS_MASK)) == 0) {
        warnings.push_back("support_transformations must contain at least one rotation.");
    }

    return warnings;
}

void RWRoomInfo::_bind_methods() {
    RW_BIND_ENUM_PROPERTY(RWRoomInfo, rw::RoomRole, role);
    RW_BIND_FLAGS_PROPERTY(RWRoomInfo, rw::RoomTransform, support_transformations);
}
