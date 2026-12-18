#pragma once

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/property_info.hpp>
#include <godot_cpp/variant/variant.hpp>

#include "godot/utils/enum_utils.hpp" // IWYU pragma: keep (EnumInfo<rw::RoomRole>)

// Declares the member `name_` plus a trivial getter/setter pair. Use in the public section of a class.
#define RW_ACCESSORS(Type, name)                                                                                       \
    Type get_##name() const { return name##_; }                                                                        \
    void set_##name(Type value) { name##_ = std::move(value); }                                                        \
                                                                                                                       \
private:                                                                                                               \
    Type name##_{};                                                                                                    \
                                                                                                                       \
public:

// Getter/setter pair for a value that lives elsewhere (e.g. a field of a wrapped core struct).
// `expr` is an lvalue expression; the setter calls emit_changed() (the class must be a Resource).
#define RW_FIELD_ACCESSORS(Type, name, expr)                                                                           \
    Type get_##name() const { return expr; }                                                                           \
    void set_##name(Type value) {                                                                                      \
        expr = std::move(value);                                                                                       \
        emit_changed();                                                                                                \
    }

// Binds get_<name>/set_<name> and registers the property. For use in _bind_methods().
// Extra arguments are passed to PropertyInfo: hint, hint_string, usage.
#define RW_BIND_PROPERTY(Class, VariantType, name, ...)                                                                \
    godot::ClassDB::bind_method(godot::D_METHOD("set_" #name, "value"), &Class::set_##name);                           \
    godot::ClassDB::bind_method(godot::D_METHOD("get_" #name), &Class::get_##name);                                    \
    ADD_PROPERTY(godot::PropertyInfo(VariantType, #name __VA_OPT__(, ) __VA_ARGS__), "set_" #name, "get_" #name)

// Enum property shown as a dropdown in the inspector. Enum must be listed with VARIANT_ENUM_CAST.
#define RW_BIND_ENUM_PROPERTY(Class, Enum, name)                                                                       \
    RW_BIND_PROPERTY(Class, godot::Variant::INT, name, godot::PROPERTY_HINT_ENUM, ::rw::gd::enum_hint<Enum>())

// Flags property shown as a checkbox list in the inspector.
#define RW_BIND_FLAGS_PROPERTY(Class, Enum, name)                                                                      \
    RW_BIND_PROPERTY(Class, godot::Variant::INT, name, godot::PROPERTY_HINT_FLAGS, ::rw::gd::flags_hint<Enum>())

// Usage for properties that are stored and shown in the inspector but not editable there (generation results).
#define RW_READ_ONLY_USAGE (godot::PROPERTY_USAGE_DEFAULT | godot::PROPERTY_USAGE_READ_ONLY)

// Read-only property without a hint. A setter still exists: it is needed for loading from .tres files.
#define RW_BIND_READONLY_PROPERTY(Class, VariantType, name)                                                            \
    RW_BIND_PROPERTY(Class, VariantType, name, godot::PROPERTY_HINT_NONE, "", RW_READ_ONLY_USAGE)
