# ECS rendering

`Render2DSystem` updates the registered view from the scene's primary camera and
runs the quad and circle submission systems. Each system queries entities with a
transform and its geometry component. Changes made to these components during
the update phase appear in the next render submission.

Entities can optionally carry `renderer::MaterialComponent`,
`renderer::RenderLayerComponent` and `renderer::RenderOrderComponent`. The
default layer is `Default`. The 2D pass sorts by layer, world Z and then order.
Circle thickness ranges from 0 to 1, with 1 producing a filled circle.

```cpp
auto entity = scene.createEntity("Script target");
auto& transform = entity.getComponent<axiom::TransformComponent>();
transform.Translation = {0.0f, 0.0f, 0.0f};
entity.addComponent<axiom::QuadRendererComponent>(glm::vec4(0, 1, 0, 1));
```

The testbed already registers `Render2DSystem` and a quad pass. A scene needs a
camera with a transform. The renderer clears the item pool at frame start.

The 2D pass accepts built materials whose shaders use its position and color
vertex layout and clip-space positions. Unbuilt materials use the default
pipeline. Mesh rendering requires its own submission system and render pass.
