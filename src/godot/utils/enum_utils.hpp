#pragma once

#include <cstdint>
#include <string_view>
#include <utility>

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <magic_enum/magic_enum.hpp>

namespace rw::gd {
    namespace detail {
        // "Count" is a sentinel enumerator and is never exposed to Godot.
        constexpr bool is_exposed(std::string_view name) { return name != "Count"; }

        inline godot::String to_upper_snake(std::string_view name) {
            return godot::String::utf8(name.data(), static_cast<int64_t>(name.size())).to_snake_case().to_upper();
        }

        // "Name:value,Name:value". Names are shown as written in C++.
        template <typename E> godot::String hint_string(bool skip_zero) {
            godot::String result;
            bool first = true;
            for (const auto& [value, name] : magic_enum::enum_entries<E>()) {
                const auto number = static_cast<int64_t>(std::to_underlying(value));
                if (!is_exposed(name) || (skip_zero && number == 0)) {
                    continue;
                }
                if (!first) {
                    result += ",";
                }
                first = false;
                result += godot::String::utf8(name.data(), static_cast<int64_t>(name.size()));
                result += ":" + godot::String::num_int64(number);
            }
            return result;
        }
    }

    // For PROPERTY_HINT_ENUM.
    template <typename E> godot::String enum_hint() { return detail::hint_string<E>(false); }

    // For PROPERTY_HINT_FLAGS (the zero value is omitted).
    template <typename E> godot::String flags_hint() { return detail::hint_string<E>(true); }

    // Registers all enumerators as class constants (the equivalent of BIND_ENUM_CONSTANT for every value).
    // VARIANT_ENUM_CAST(E) is still required at global scope.
    template <typename E>
    void bind_enum(const godot::StringName& class_name, const godot::StringName& enum_name, bool is_bitfield = false) {
        for (const auto& [value, name] : magic_enum::enum_entries<E>()) {
            if (!detail::is_exposed(name)) {
                continue;
            }
            godot::ClassDB::bind_integer_constant(class_name, enum_name, detail::to_upper_snake(name),
                                                  static_cast<uint64_t>(std::to_underlying(value)), is_bitfield);
        }
    }
}
