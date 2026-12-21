-- Many instances of one file. Each keeps its own phase and time.
local transform = script.entity:getComponent(TransformComponent)
local start = transform.Translation
local elapsed = 0

return {
    onUpdate = function(dt: number)
        elapsed += dt
        transform.Translation = Vec3.new(start.x, start.y + math.sin(elapsed * 3 + start.x * 0.1) * 6, start.z)
    end,
}
