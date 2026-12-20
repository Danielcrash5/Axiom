#pragma once

#include <axiom/reflection/TypeRegistry.h>
#include <meta>
#include <cstddef>
#include <string_view>
#include <type_traits>
#include <utility>

namespace axiom::reflection {

// Only explicitly marked public members are exposed to reflection consumers.
struct Expose {};

// Store text by value so annotations never contain pointers.
struct DisplayName {
    char text[64]{};

    template <std::size_t N>
    consteval DisplayName(const char (&value)[N]) {
        static_assert(N <= sizeof(text), "Reflection display name is too long");
        for (std::size_t i = 0; i < N; ++i) text[i] = value[i];
    }

    constexpr DisplayName() = default;
    constexpr std::string_view View() const { return text; }
};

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

template <typename T>
consteval std::string_view TypeName() {
    return std::meta::identifier_of(^^T);
}

// The visitor receives the declaring type, name, typed pointer and display name.
// Static functions are passed as ordinary function pointers.
// Public bases are visited first. Virtual overrides are treated as declarations
// of their own and need their own annotation to be visited.
template <typename T, typename Visitor>
void VisitExposed(Visitor&& visitor) {
    static constexpr auto bases = std::define_static_array(
        std::meta::bases_of(^^T, std::meta::access_context::unprivileged()));
    template for (constexpr auto base : bases) {
        using Base = [:std::meta::type_of(base):];
        VisitExposed<Base>(visitor);
    }

    static constexpr auto members = std::define_static_array(
        std::meta::members_of(^^T, std::meta::access_context::unprivileged()));
    template for (constexpr auto member : members) {
        if constexpr ((std::meta::is_nonstatic_data_member(member) ||
                       std::meta::is_function(member)) &&
                      std::meta::has_identifier(member) && IsExposed(member)) {
            static_assert(!std::meta::is_bit_field(member),
                          "Exposed bit-fields cannot be represented by member pointers");
            visitor.template operator()<T>(std::meta::identifier_of(member), &[:member:],
                                           GetDisplayName(member));
        }
    }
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
    VisitExposed<T>([&]<typename Declaring>(std::string_view name, auto pointer, DisplayName displayName) {
        using Pointer = decltype(pointer);
        using Member = typename detail::MemberType<Pointer>::Type;
        constexpr auto kind = (std::is_member_function_pointer_v<Pointer> || std::is_pointer_v<Pointer>)
                                  ? MemberKind::Function : MemberKind::Field;
        description.members.push_back({std::string(name), std::string(displayName.View()),
                                       std::string(detail::TypeSpelling<Member>()),
                                       std::string(TypeName<Declaring>()), kind});
    });
    return description;
}

} // namespace axiom::reflection
