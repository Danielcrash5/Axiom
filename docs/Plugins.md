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

Include `axiom/plugins/PluginApi.h` in the module and export the C function
`AxiomGetPluginApi(uint32_t hostVersion)`. Return a pointer to a static
`AxiomPluginApi` when the version matches. The module supplies creation,
destruction, update and state serialization callbacks. Callbacks must return
normally and must not transfer ownership of C++ objects across the boundary.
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
