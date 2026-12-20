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

The testbed loads `testbed/assets/scripts/reflection_demo.luau` and moves a
small green quad. Edit the file and restart the testbed to try a change.
The initial binder supports exposed data fields. Binding reflected methods
and a reusable script component remain future work.
