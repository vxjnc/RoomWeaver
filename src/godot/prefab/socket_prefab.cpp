#include "socket_prefab.hpp"

using namespace godot;

void RWSocketPrefab::_bind_methods() {
    RW_BIND_PROPERTY(RWSocketPrefab, Variant::INT, id, PROPERTY_HINT_RANGE, vformat("0,%d,1", rw::gd::MAX_CORE_ID));
    RW_BIND_PROPERTY(RWSocketPrefab, Variant::VECTOR2I, start);
    RW_BIND_PROPERTY(RWSocketPrefab, Variant::VECTOR2I, end);
}
