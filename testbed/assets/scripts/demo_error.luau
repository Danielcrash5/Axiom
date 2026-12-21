-- Fails after 4 s. Expect one log entry and a frozen quad.
local transform = script.entity:getComponent(TransformComponent)
local start = transform.Translation
local age = 0

return {
    onUpdate = function(dt: number)
        age += dt
        transform.Translation = Vec3.new(start.x + math.sin(age * 4) * 8, start.y, start.z)
        if age > 4 then
            error("intentional demo error")
        end
    end,
}
