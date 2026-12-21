-- Hangs after 5 s. The time limit must stop it.
local transform = script.entity:getComponent(TransformComponent)
local start = transform.Translation
local age = 0

return {
    onUpdate = function(dt: number)
        age += dt
        transform.Translation = Vec3.new(start.x + math.sin(age * 4) * 8, start.y, start.z)
        if age > 5 then
            while true do end
        end
    end,
}
