-- I, J, K, L or the left stick move the quad, Space changes its color.
local transform = script.entity:getComponent(TransformComponent)
local quad = script.entity:getComponent(QuadRendererComponent)
local highlighted = false

local function axis(negative: string, positive: string): number
    return (if Input.isKeyPressed(positive) then 1 else 0) - (if Input.isKeyPressed(negative) then 1 else 0)
end

return {
    onUpdate = function(dt: number)
        local stick = Input.getGamepadLeftStick(0)
        local p = transform.Translation
        local x = axis("J", "L") + stick.x
        local y = axis("K", "I") - stick.y
        transform.Translation = Vec3.new(p.x + x * 60 * dt, p.y + y * 60 * dt, p.z)

        if Input.wasKeyPressed("Space") then
            highlighted = not highlighted
            quad.Color = if highlighted then Vec4.new(1, 1, 0.2, 1) else Vec4.new(1, 1, 1, 1)
        end
    end,
}
