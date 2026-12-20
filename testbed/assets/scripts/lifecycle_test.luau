local transform = script.entity:getComponent(TransformComponent)
local ticks = 0

return {
    onCreate = function()
        transform.Translation = Vec3.new(10, 0, 0)
    end,
    onUpdate = function(dt: number)
        ticks += 1
        transform.Translation = Vec3.new(10 + ticks, dt, 0)
    end,
    onDestroy = function()
        transform.Translation = Vec3.new(-1, 0, 0)
    end,
}
