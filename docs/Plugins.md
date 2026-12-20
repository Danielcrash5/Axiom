# C++ plugins

`PluginManager` loads native modules on the engine thread. The host owns the
`TypeRegistry` and must keep it alive until the manager is destroyed.

```cpp
axiom::reflection::TypeRegistry types;
axiom::PluginManager plugins(types);
std::string error;
if (plugins.load("plugins/gameplay.dll", error)) {
    plugins.update(dt);
}
// Reload explicitly after rebuilding:
plugins.reload("Gameplay", "plugins/gameplay.dll", error);
```

Include `axiom/plugins/PluginApi.h` in the module and export the C function
`AxiomGetPluginApi(uint32_t hostVersion)`. Return a pointer to a static
`AxiomPluginApi` when the version matches. The module supplies creation,
destruction, update and state serialization callbacks. Callbacks must return
normally and must not transfer ownership of C++ objects across the boundary.
Type names use the form `PluginName::TypeName` and are registered as
metadata in the host registry.

Reload copies the new library to a temporary file, creates a replacement,
restores the saved bytes and then releases the old instance and library.
A failed load or state restoration leaves the old instance running. State
formats and their version compatibility are the plugin's responsibility.
The host currently exposes type names only. ECS access, reflected fields,
script factories and automatic file watching remain future work.

The test modules in `tests/plugins/CounterPlugin.cpp` demonstrate the ABI.
