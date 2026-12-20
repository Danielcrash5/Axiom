# Reflection

The reflection target uses C++26 reflection and annotations. The current Windows
toolchain is GCC 16.2 with `-freflection`. The engine exports the
`axiom_reflection` target and its C++26 settings to consumers. Standalone
targets can link `axiom_reflection` directly.

`axiom/reflection/EngineTypes.h` provides `RegisterEngineTypes(registry)` for
the transform, quad, circle and camera components. Registration is explicit.
The engine component fields marked with `Expose` are available to visitors
and descriptions. Call registration when initializing the host registry.

```cpp
#include <axiom/reflection/Reflection.h>

struct Player {
    [[=axiom::reflection::Expose{}]]
    [[=axiom::reflection::DisplayName{"Health"}]]
    int health = 100;

    [[=axiom::reflection::Expose{}]]
    void Heal(int amount) { health += amount; }
};

axiom::reflection::TypeRegistry registry;
registry.Register(axiom::reflection::Describe<Player>("Game::Player", "Game"));
```

`VisitExposed<T>` visits annotated public members of public bases first, then
members declared by `T`. The visitor is a templated callable receiving the
declaring type, the C++ name, a typed pointer and a `DisplayName` value.
Static functions are passed as ordinary function pointers. Overrides require
their own `Expose` annotation to appear as separate declarations. Bit-fields
cannot be exposed through member pointers. Overloaded members may require an
explicit wrapper until overload selection is supported.

`Describe<T>` copies names, member kinds and type spellings into an owning
description. Supply a stable, module-qualified name for the type ID. Type
spellings are compiler-dependent and should not be used as persistent IDs.
The registry rejects duplicate IDs and invalid IDs. Call `RemoveModule` before
unloading a module. Registry descriptions contain metadata only. Typed member
pointers obtained through the visitor must not outlive their module.

The registry is currently host-local and requires external synchronization
for concurrent access. Module loading and Luau bindings are separate work.

Run the reflection tests with

```powershell
cmake --build --preset x64-Debug-Build --target axiom_reflection_tests
ctest --test-dir out/build/x64-Debug -R '^Reflection\.' --output-on-failure
```
