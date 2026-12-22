# C++ plugins

`PluginManager` loads native modules on the engine thread. The host owns the
`TypeRegistry` and must keep it alive until the manager is destroyed.

```cpp
axiom::reflection::TypeRegistry types;
axiom::PluginManager plugins(types);
std::string error;
if (plugins.load("plugins/gameplay.dll", error))
    plugins.setAutoReload("Gameplay", true);
// Each frame, on the engine thread:
plugins.update(scene, dt);
// Reload explicitly after rebuilding:
plugins.reload("Gameplay", "plugins/gameplay.dll", error);
```

## C++ module SDK

```cpp
#include <axiom/plugins/Module.h>

class Gameplay : public axiom::plugins::Module {
public:
    bool onStart() { return true; }
    void onUpdate(const AxiomFrame& frame) { /* use frame.host */ }
    void onStop() {}
};

extern "C" AXIOM_PLUGIN_EXPORT const AxiomPluginApi* AxiomGetPluginApi(uint32_t version) {
    static const auto api = axiom::plugins::makeModuleApi<Gameplay>("Gameplay", AXIOM_MODULE_RUNTIME);
    return version == AXIOM_PLUGIN_ABI_VERSION ? &api : nullptr;
}
```

The SDK supplies default lifecycle and empty-state methods. Override
`saveState` and `loadState` for persistent state. Startup returns false on
failure. A failed update disables that instance until reload. Runtime hosts
reject editor modules. Pass `true` to the manager constructor to allow both.
The C ABI remains available in `PluginApi.h`. Callbacks must return normally
and ownership of C++ objects stays inside the allocating module.

The version 3 ABI requires rebuilding version 2 plugins. The design takes
inspiration from [Godot GDExtension](https://docs.godotengine.org/en/stable/classes/class_gdextension.html)
and [Unreal modules](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-modules)
for a versioned boundary and explicit module lifecycle.
Type names use the form `PluginName::TypeName`. Declare fields using
`AxiomField` and `AxiomValueType` in the API's type descriptors. The host
copies these descriptions into the reflection registry. `AxiomTypeId` computes
the same IDs as the host registry. The name `Axiom` is reserved for the engine.

During update, the frame's host functions enumerate scene entities and
add, remove, inspect or edit components by type ID. Built-in components expose
their `ScriptVisible` fields. Plugin components store typed field values in
the scene's ECS. Vector values use x, y, z, w order, including quaternions.
Frame pointers are valid only during the callback.

Reload copies the new library to a temporary file, creates a replacement,
restores the saved bytes and then releases the old instance and library.
A failed load or state restoration leaves the old instance running. State
formats and their version compatibility are the plugin's responsibility.
Automatic reload watches the original library's modification time and size.
Changes must remain stable for 200 ms. Read failures with `takeErrors()`.
Reload currently requires the same component schema. Schema migration and
plugin-defined Luau bindings remain future work. On unload, component values
remain in the scene and can be reused by a later compatible plugin.

The test modules in `tests/plugins/CounterPlugin.cpp` demonstrate the ABI.
