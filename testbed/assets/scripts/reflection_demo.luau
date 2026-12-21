local transform = script.entity:getComponent(TransformComponent)
local elapsed = 0

return {
    onUpdate = function(dt: number)
        elapsed += dt
        transform.Translation = Vec3.new(math.sin(elapsed * 2) * 55, -65, 0.3)
    end,
}
