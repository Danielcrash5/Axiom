# Luau scripting

Lunaris 1.0.0 is vendored under `thirdparty/Lunaris`. Link the
`axiom_scripting` CMake target to use the reflection bindings.

`RegisterEngineBindings` registers the reflected transform, quad, circle and
camera properties together with `Vec3`, `Vec4` and `Quaternion`. It also
populates `lunaris::TypeDeclarations`. Call `render()` on the declarations to
produce the Luau type-checking module.

```cpp
lunaris::State state;
state.openLibraries(lunaris::Library::base, lunaris::Library::math);
lunaris::TypeDeclarations declarations;
axiom::scripting::RegisterEngineBindings(state, declarations);
axiom::scripting::SetScriptContext(state, declarations, scene, entity);
```

```lua
local transform = script.entity:getComponent(TransformComponent)
transform.Translation = Vec3.new(1, 2, 3)
```

Component handles resolve through the entity on each access. They report an
error after the entity, component or scene is removed. Use the scene and its
Lunaris state on the same thread. Vector properties are returned by value,
so assign the modified vector back to the component.

Each script instance has its own state and `script` context. `getComponent`
accepts the registered component type and reports an error for unknown or
missing components.

## Script components

Link `axiom_scripting` and register `axiom::ScriptSystem` with the application
system manager. Attach a component to an entity to start a script on the next
update.

```cpp
entity.addComponent<axiom::ScriptComponent>(
    axiom::ScriptComponent::Luau("game://scripts/player.luau"));
// For a class derived from axiom::NativeScript:
// axiom::ScriptComponent::Native<PlayerScript>()
```

Luau paths must be qualified with a mounted VFS name. The script system reads
the source through `VFS::readTextFile` and uses the virtual path in diagnostics.
Mount the directory before the first update, for example with
`VFS::mountPath("game", physicalAssetDirectory)`.

Luau files return a function accepting delta time, or a table with optional
`onCreate()`, `onUpdate(dt)` and `onDestroy()` callbacks. Each component
owns an independent Luau state. Native scripts override the corresponding
virtual methods and can access their entity through `entity()`.

Replacing or removing the component ends the old instance on the next update.
The application stops scripts during shutdown. Call `stopScene(scene)` before
discarding a scene manually. When an entity has already been destroyed, its
entity handle is no longer usable during `onDestroy`. Errors disable the
affected instance until its definition is replaced. Read them with
`ScriptSystem::takeErrors()`.

The testbed attaches `reflection_demo.luau` to a green quad. Restart the
testbed after editing the file. The binder currently supports reflected data
fields. Binding reflected methods and live reload remain future work.
