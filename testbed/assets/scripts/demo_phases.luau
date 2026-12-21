-- Green once all four phases have run, red until then.
local quad = script.entity:getComponent(QuadRendererComponent)
local seen = {}

local function mark(phase: string)
    return function(dt: number)
        seen[phase] = true
        if seen.pre and seen.fixed and seen.update and seen.post then
            quad.Color = Vec4.new(0.2, 0.9, 0.3, 1)
        end
    end
end

return {
    onPreUpdate = mark("pre"),
    onFixedUpdate = mark("fixed"),
    onUpdate = mark("update"),
    onPostUpdate = mark("post"),
}
