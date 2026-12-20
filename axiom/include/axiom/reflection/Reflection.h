#pragma once

#include <axiom/reflection/TypeRegistry.h>
#include <axiom/reflection/Annotations.h>
#include <meta>
#include <cstddef>
#include <string_view>
#include <type_traits>
#include <utility>

namespace axiom::reflection {

consteval DisplayName GetDisplayName(std::meta::info entity) {
    for (auto annotation : std::meta::annotations_of(entity)) {
        if (std::meta::type_of(annotation) == ^^const DisplayName) {
            return std::meta::extract<DisplayName>(annotation);
        }
    }
    return {};
}

consteval bool IsExposed(std::meta::info member) {
    for (auto annotation : std::meta::annotations_of(member)) {
        if (std::meta::type_of(annotation) == ^^const Expose) {
            return true;
        }
    }
    return false;
}

template <typename Annotation>
consteval bool HasAnnotation(std::meta::info entity) {
    for (auto annotation : std::meta::annotations_of(entity)) {
        if (std::meta::type_of(annotation) == ^^const Annotation) return true;
    }
    return false;
}

consteval std::optional<Range> GetRange(std::meta::info entity) {
    for (auto annotation : std::meta::annotations_of(entity)) {
        if (std::meta::type_of(annotation) == ^^const Range)
            return std::meta::extract<Range>(annotation);
    }
    return std::nullopt;
}

enum class Visibility { Exposed, Script, Inspector, Any };

consteval bool IsVisible(std::meta::info entity, Visibility visibility) {
    switch (visibility) {
        case Visibility::Exposed: return IsExposed(entity);
        case Visibility::Script: return HasAnnotation<ScriptVisible>(entity);
        case Visibility::Inspector: return HasAnnotation<InspectorVisible>(entity);
        case Visibility::Any: return IsExposed(entity) || HasAnnotation<ScriptVisible>(entity) ||
                                     HasAnnotation<InspectorVisible>(entity);
    }
    return false;
}

template <typename T>
consteval std::string_view TypeName() {
    return std::meta::identifier_of(^^T);
}

// The visitor receives the declaring type, name, typed pointer and display name.
// Static functions are passed as ordinary function pointers.
// Public bases are visited first. Virtual overrides are treated as declarations
// of their own and need their own annotation to be visited.
template <typename T, Visibility Mode = Visibility::Exposed, typename Visitor>
void VisitExposedConstants(Visitor&& visitor) {
    static constexpr auto bases = std::define_static_array(
        std::meta::bases_of(^^T, std::meta::access_context::unprivileged()));
    template for (constexpr auto base : bases) {
        using Base = [:std::meta::type_of(base):];
        VisitExposedConstants<Base, Mode>(visitor);
    }

    static constexpr auto members = std::define_static_array(
        std::meta::members_of(^^T, std::meta::access_context::unprivileged()));
    template for (constexpr auto member : members) {
        if constexpr ((std::meta::is_nonstatic_data_member(member) ||
                       std::meta::is_function(member)) &&
                      std::meta::has_identifier(member) && IsVisible(member, Mode)) {
            static_assert(!std::meta::is_bit_field(member),
                          "Exposed bit-fields cannot be represented by member pointers");
            if constexpr (requires { visitor.template operator()<T, &[:member:]>(
                                         std::meta::identifier_of(member), GetDisplayName(member), GetRange(member)); }) {
                visitor.template operator()<T, &[:member:]>(std::meta::identifier_of(member),
                                                            GetDisplayName(member), GetRange(member));
            } else {
                visitor.template operator()<T, &[:member:]>(std::meta::identifier_of(member),
                                                            GetDisplayName(member));
            }
        }
    }
}

template <typename T, typename Visitor>
void VisitExposed(Visitor&& visitor) {
    VisitExposedConstants<T>([&]<typename Declaring, auto Pointer>(std::string_view name, DisplayName displayName) {
        visitor.template operator()<Declaring>(name, Pointer, displayName);
    });
}

namespace detail {
template <typename> struct MemberType;
template <typename M, typename C> struct MemberType<M C::*> { using Type = M; };
template <typename M> struct MemberType<M*> { using Type = M; };

template <typename T>
consteval std::string_view TypeSpelling() {
    return std::meta::display_string_of(^^T);
}
} // namespace detail

// Build an owning description that can be stored in a runtime registry.
template <typename T>
TypeDescription Describe(std::string qualifiedName, std::string module) {
    TypeDescription description{MakeTypeId(qualifiedName), std::move(qualifiedName),
                                std::move(module), {}};
    VisitExposedConstants<T, Visibility::Any>([&]<typename Declaring, auto Pointer>(std::string_view name, DisplayName displayName, std::optional<Range> range) {
        using PointerType = decltype(Pointer);
        using Member = typename detail::MemberType<PointerType>::Type;
        constexpr auto kind = (std::is_member_function_pointer_v<PointerType> || std::is_pointer_v<PointerType>)
                                  ? MemberKind::Function : MemberKind::Field;
        description.members.push_back({std::string(name), std::string(displayName.View()),
                                       std::string(detail::TypeSpelling<Member>()),
                                       std::string(TypeName<Declaring>()), kind, range});
    });
    return description;
}

} // namespace axiom::reflection
