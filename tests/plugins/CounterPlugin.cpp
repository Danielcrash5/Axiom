#include <axiom/plugins/Module.h>
#include <cstring>

namespace {
void visit(void* data, uint64_t entity) {
    auto* frame = static_cast<const AxiomFrame*>(data);
    const auto type = AxiomTypeId("Counter::Counter");
    const auto transform = AxiomTypeId("Axiom::TransformComponent");
    if (!frame->host->addComponent(frame, entity, type)) return;
    AxiomValue value{};
    value.type = AXIOM_F32;
    value.data.f32 = static_cast<float>(COUNTER_STEP);
    frame->host->writeField(frame, entity, type, "Speed", &value);
    AxiomValue speed{};
    if (frame->host->readField(frame, entity, type, "Speed", &speed) &&
        frame->host->readField(frame, entity, transform, "Translation", &value)) {
        value.data.vector[0] += speed.data.f32;
        frame->host->writeField(frame, entity, transform, "Translation", &value);
    }
}

class Counter : public axiom::plugins::Module {
public:
    bool onStart() { return COUNTER_STEP != 6; }
    void onUpdate(const AxiomFrame& frame) {
        value += COUNTER_STEP;
        frame.host->eachEntity(&frame, visit, const_cast<AxiomFrame*>(&frame));
    }
    bool saveState(void* buffer, size_t* size) {
        if (!size) return false;
        if (!buffer) { *size = sizeof(value); return true; }
        if (*size < sizeof(value)) return false;
        std::memcpy(buffer, &value, sizeof(value));
        *size = sizeof(value);
        return true;
    }
    bool loadState(const void* buffer, size_t size) {
#if COUNTER_STEP == 3
        return false;
#endif
        if (!buffer || size != sizeof(value)) return false;
        std::memcpy(&value, buffer, sizeof(value));
        return true;
    }
private:
    int value = 0;
};

#if COUNTER_STEP == 4
const AxiomField fields[] = {{"Speed", AXIOM_F32}, {"Extra", AXIOM_BOOL}};
const AxiomType types[] = {{"Counter::Counter", fields, 2}};
#else
const AxiomField fields[] = {{"Speed", AXIOM_F32}};
const AxiomType types[] = {{"Counter::Counter", fields, 1}};
#endif
}

extern "C" AXIOM_PLUGIN_EXPORT const AxiomPluginApi* AxiomGetPluginApi(uint32_t version) {
    static const auto api = axiom::plugins::makeModuleApi<Counter>("Counter",
        COUNTER_STEP == 5 ? AXIOM_MODULE_EDITOR : AXIOM_MODULE_RUNTIME, types, 1);
    return version == AXIOM_PLUGIN_ABI_VERSION ? &api : nullptr;
}
