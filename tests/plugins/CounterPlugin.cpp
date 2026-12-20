#include <axiom/plugins/PluginApi.h>
#include <cstring>
#include <new>

namespace {
struct Counter { int value = 0; };
void* create() { return new (std::nothrow) Counter; }
void destroy(void* instance) { delete static_cast<Counter*>(instance); }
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
void update(void* instance, const AxiomFrame* frame) {
    static_cast<Counter*>(instance)->value += COUNTER_STEP;
    frame->host->eachEntity(frame, visit, const_cast<AxiomFrame*>(frame));
}
int save(void* instance, void* buffer, size_t* size) {
    if (!size) return 0;
    if (!buffer) { *size = sizeof(int); return 1; }
    if (*size < sizeof(int)) return 0;
    std::memcpy(buffer, &static_cast<Counter*>(instance)->value, sizeof(int));
    *size = sizeof(int);
    return 1;
}
int load(void* instance, const void* buffer, size_t size) {
#if COUNTER_STEP == 3
    return 0;
#endif
    if (!buffer || size != sizeof(int)) return 0;
    std::memcpy(&static_cast<Counter*>(instance)->value, buffer, sizeof(int));
    return 1;
}
#if COUNTER_STEP == 4
const AxiomField fields[] = {{"Speed", AXIOM_F32}, {"Extra", AXIOM_BOOL}};
const AxiomType types[] = {{"Counter::Counter", fields, 2}};
#else
const AxiomField fields[] = {{"Speed", AXIOM_F32}};
const AxiomType types[] = {{"Counter::Counter", fields, 1}};
#endif
const AxiomPluginApi api{AXIOM_PLUGIN_ABI_VERSION, "Counter", types, 1, create, destroy, update, save, load};
}

extern "C" AXIOM_PLUGIN_EXPORT const AxiomPluginApi* AxiomGetPluginApi(uint32_t version) {
    return version == AXIOM_PLUGIN_ABI_VERSION ? &api : nullptr;
}
