#pragma once

#include <axiom/reflection/Reflection.h>
#include <lunaris/declarations.h>
#include <lunaris/state.h>
#include <functional>
#include <memory>
#include <type_traits>

namespace axiom::scripting {

// Copies of this handle refer to the same component. The component remains
// alive for as long as a script retains a handle.
template <typename T>
class ComponentHandle {
public:
    ComponentHandle() : ComponentHandle(std::make_shared<T>()) {}
    explicit ComponentHandle(std::shared_ptr<T> component) {
        if (!component) throw std::invalid_argument("ComponentHandle requires a component");
        m_resolve = [component = std::move(component)]() -> T& { return *component; };
    }
    explicit ComponentHandle(std::function<T&()> resolve) : m_resolve(std::move(resolve)) {
        if (!m_resolve) throw std::invalid_argument("ComponentHandle requires a resolver");
    }

    template <auto Member>
    using Value = typename reflection::detail::MemberType<decltype(Member)>::Type;

    template <auto Member>
    Value<Member> Get() const { return m_resolve().*Member; }

    template <auto Member>
    void Set(std::conditional_t<std::is_class_v<Value<Member>>, const Value<Member>&, Value<Member>> value) {
        m_resolve().*Member = value;
    }

private:
    std::function<T&()> m_resolve;
};

// Register value types used by properties before registering their owners.
template <typename T>
void BindReflectedType(lunaris::State& state, lunaris::TypeDeclarations& declarations,
                       std::string_view name) {
    using Handle = ComponentHandle<T>;
    auto builder = state.registerUserType<Handle>(name);
    declarations.userType<Handle>(name);
    builder.template constructor<>();
    declarations.constructor<Handle>();
    reflection::VisitExposedConstants<T>([&]<typename Declaring, auto Pointer>(std::string_view memberName,
                                                                            reflection::DisplayName) {
        using PointerType = decltype(Pointer);
        if constexpr (std::is_member_object_pointer_v<PointerType>) {
            using Member = typename reflection::detail::MemberType<PointerType>::Type;
            builder.property(memberName, &Handle::template Get<Pointer>, &Handle::template Set<Pointer>);
            declarations.property<Handle, Member>(memberName);
        } else {
            static_assert(std::is_member_object_pointer_v<PointerType>,
                          "Component bindings currently support exposed fields");
        }
    });
}

template <typename T, typename Builder, typename Member>
void BindProperty(Builder& builder, lunaris::TypeDeclarations& declarations,
                  std::string_view name, Member T::*pointer) {
    builder.property(name, pointer);
    declarations.property<T, Member>(name);
}

} // namespace axiom::scripting
