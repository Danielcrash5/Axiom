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

`SetScriptContext` is meant for unsandboxed tool states. `ScriptSystem` sets up
`script` itself, see below.

`script.entity` also offers `getName()`, `setName()`, `addTag()`, `removeTag()`,
`hasTag()` and the deferred `destroy()`.

## Input

`RegisterInputBindings(scripts, inputSystem)` adds the read-only table `Input`
with actions, axes, keyboard, mouse, gamepad, joystick and custom devices. See
`InputBindings.h` for the list. Use actions for gameplay so rebinding works.
In `onFixedUpdate`, `wasActionPressed` and `wasActionReleased` report each edge
exactly once. The raw `was...` functions raise an error there. Touch is not
bound yet, and `Input` has no Luau type declarations.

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

All Luau instances of one `ScriptSystem` share one sandboxed state. A script
returns a table of optional callbacks: `onCreate()`, `onPreUpdate(dt)`,
`onFixedUpdate(dt)`, `onUpdate(dt)`, `onPostUpdate(dt)` and `onDestroy()`.

```lua
local entity = script.entity -- every instance has its own script
local elapsed = 0           -- per instance

return {
    onUpdate = function(dt: number) elapsed += dt end,
}
```

Each file is compiled once. The system wraps it in a function and runs that
once per instance, so locals are per instance and code outside the callbacks
repeats for every instance. Globals assigned by the file are shared by all
instances of that file. Because of the wrapper, `export type` and compiler
directives such as `--!native` do not work in these files.

Every load and callback has a 10 ms time limit, and the state is limited to
256 MB. Pass `lunaris::SandboxOptions` to the constructor to change this. Call
`reloadScripts()` to pick up edited files.

Instances are created and removed in `preUpdate`. An instance added later in a
frame starts in the next one. The call order between instances is unspecified.
Native scripts override the corresponding virtual methods and can access their
entity through `entity()`.

Replacing or removing the component ends the old instance in the next `preUpdate`.
The application stops scripts during shutdown. Call `stopScene(scene)` before
discarding a scene manually. `Entity::destroy()` and
`Scene::destroyEntity()` only mark the entity, which then gets no further update
callbacks. After `postUpdate`, `onDestroy` runs while all components still
exist, then the entity is removed. Destroying through flecs directly skips
this. Errors disable the
affected instance until its definition is replaced. Read them with
`ScriptSystem::takeErrors()`.

The testbed attaches `reflection_demo.luau` to a green quad. Restart the
testbed after editing the file, because nothing calls `reloadScripts()` yet. The binder currently supports reflected data
fields. Binding reflected methods and file watching remain future work.

The default testbed scene also runs the `demo_*.luau` scripts: a wave of 20
instances, an indicator that turns green after all four phases, a quad that
destroys itself, one intentional error and one intentional timeout.
