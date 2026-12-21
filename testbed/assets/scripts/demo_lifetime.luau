-- Tags itself, turns yellow after 2 s and destroys itself after 3 s.
local entity = script.entity
local quad = entity:getComponent(QuadRendererComponent)
local age = 0

return {
    onCreate = function()
        entity:addTag("temporary")
    end,
    onUpdate = function(dt: number)
        age += dt
        if age > 2 and entity:hasTag("temporary") then
            entity:removeTag("temporary")
            entity:setName("Doomed")
            quad.Color = Vec4.new(1, 0.8, 0.1, 1)
        end
        if age > 3 then
            entity:destroy()
        end
    end,
}
