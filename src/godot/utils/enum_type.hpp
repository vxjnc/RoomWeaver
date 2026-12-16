#pragma once

#include <cstdint>
#include <type_traits>
#include <utility>

#include <godot_cpp/core/binder_common.hpp>
#include <godot_cpp/core/type_info.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace rw::gd {
    // Specialize once per enum exposed to Godot. `name` is the qualified Godot enum name: "OwnerClass::EnumName".
    //   template <> struct EnumInfo<rw::RoomRole> { static constexpr const char* name = "RWFlowNode::RoomRole"; };
    template <typename E> struct EnumInfo {
        static_assert(sizeof(E) == 0, "Missing rw::gd::EnumInfo<E> specialization: include the header that declares it "
                                      "(it must be visible before E is used in a bound signature).");
    };

    // Thin wrapper that lets any enum (including `enum class`) be used in bound method signatures.
    // Converts implicitly to and from E; the Godot-facing machinery is specialized below.
    template <typename E>
        requires std::is_enum_v<E>
    class Enum {
    public:
        constexpr Enum() = default;
        constexpr Enum(E value) : value_(value) {}

        constexpr operator E() const { return value_; }

        // Needed by godot-cpp when a bound method returns the enum (r_ret = ...).
        operator godot::Variant() const { return godot::Variant(static_cast<int64_t>(std::to_underlying(value_))); }

    private:
        E value_{};
    };

    // Same as Enum<E>, but Godot treats it as a bitfield (checkbox list in the inspector, bitwise ops in GDScript).
    // E must define bitwise operators (see MAGIC_ENUM_DEFINE_BITWISE_OPERATORS) so combined values are still an E.
    template <typename E>
        requires std::is_enum_v<E>
    class Flags {
    public:
        constexpr Flags() = default;
        constexpr Flags(E value) : value_(value) {}

        constexpr operator E() const { return value_; }

        operator godot::Variant() const { return godot::Variant(static_cast<int64_t>(std::to_underlying(value_))); }

    private:
        E value_{};
    };
}

namespace godot {
    namespace detail {
        template <typename E> struct EnumWrapperTypeInfo {
            static constexpr Variant::Type VARIANT_TYPE = Variant::INT;
            static constexpr GDExtensionClassMethodArgumentMetadata METADATA =
                GDEXTENSION_METHOD_ARGUMENT_METADATA_NONE;

            static inline PropertyInfo get_class_info() {
                return make_property_info(Variant::Type::INT, "", PROPERTY_HINT_NONE, "",
                                          PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_CLASS_IS_ENUM,
                                          enum_qualified_name_to_class_info_name(rw::gd::EnumInfo<E>::name));
            }
        };
    }

    // The four forms mirror TEMPL_MAKE_ENUM_TYPE_INFO.
    template <typename E> struct GetTypeInfo<rw::gd::Enum<E>> : detail::EnumWrapperTypeInfo<E> {};
    template <typename E> struct GetTypeInfo<rw::gd::Enum<E> const> : detail::EnumWrapperTypeInfo<E> {};
    template <typename E> struct GetTypeInfo<rw::gd::Enum<E>&> : detail::EnumWrapperTypeInfo<E> {};
    template <typename E> struct GetTypeInfo<const rw::gd::Enum<E>&> : detail::EnumWrapperTypeInfo<E> {};

    namespace detail {
        template <typename E> struct FlagsWrapperTypeInfo {
            static constexpr Variant::Type VARIANT_TYPE = Variant::INT;
            static constexpr GDExtensionClassMethodArgumentMetadata METADATA =
                GDEXTENSION_METHOD_ARGUMENT_METADATA_NONE;

            static inline PropertyInfo get_class_info() {
                return make_property_info(Variant::Type::INT, "", PROPERTY_HINT_NONE, "",
                                          PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_CLASS_IS_BITFIELD,
                                          enum_qualified_name_to_class_info_name(rw::gd::EnumInfo<E>::name));
            }
        };
    }

    template <typename E> struct GetTypeInfo<rw::gd::Flags<E>> : detail::FlagsWrapperTypeInfo<E> {};
    template <typename E> struct GetTypeInfo<rw::gd::Flags<E> const> : detail::FlagsWrapperTypeInfo<E> {};
    template <typename E> struct GetTypeInfo<rw::gd::Flags<E>&> : detail::FlagsWrapperTypeInfo<E> {};
    template <typename E> struct GetTypeInfo<const rw::gd::Flags<E>&> : detail::FlagsWrapperTypeInfo<E> {};

    template <typename E> struct VariantCaster<rw::gd::Flags<E>> {
        static _FORCE_INLINE_ rw::gd::Flags<E> cast(const Variant& p_variant) {
            return rw::gd::Flags<E>(static_cast<E>(p_variant.operator int64_t()));
        }
    };

    template <typename E> struct PtrToArg<rw::gd::Flags<E>> {
        _FORCE_INLINE_ static rw::gd::Flags<E> convert(const void* p_ptr) {
            return rw::gd::Flags<E>(static_cast<E>(*reinterpret_cast<const int64_t*>(p_ptr)));
        }
        typedef int64_t EncodeT;
        _FORCE_INLINE_ static void encode(rw::gd::Flags<E> p_val, void* p_ptr) {
            *reinterpret_cast<int64_t*>(p_ptr) = static_cast<int64_t>(std::to_underlying(static_cast<E>(p_val)));
        }
    };

    template <typename E> struct VariantCaster<rw::gd::Enum<E>> {
        static _FORCE_INLINE_ rw::gd::Enum<E> cast(const Variant& p_variant) {
            return rw::gd::Enum<E>(static_cast<E>(p_variant.operator int64_t()));
        }
    };

    template <typename E> struct PtrToArg<rw::gd::Enum<E>> {
        _FORCE_INLINE_ static rw::gd::Enum<E> convert(const void* p_ptr) {
            return rw::gd::Enum<E>(static_cast<E>(*reinterpret_cast<const int64_t*>(p_ptr)));
        }
        typedef int64_t EncodeT;
        _FORCE_INLINE_ static void encode(rw::gd::Enum<E> p_val, void* p_ptr) {
            *reinterpret_cast<int64_t*>(p_ptr) = static_cast<int64_t>(std::to_underlying(static_cast<E>(p_val)));
        }
    };
}
