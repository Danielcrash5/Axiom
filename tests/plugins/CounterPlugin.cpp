#include <axiom/plugins/PluginApi.h>
#include <cstring>
#include <new>

namespace {
struct Counter { int value = 0; };
void* create() { return new (std::nothrow) Counter; }
void destroy(void* instance) { delete static_cast<Counter*>(instance); }
void update(void* instance, double) { static_cast<Counter*>(instance)->value += COUNTER_STEP; }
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
const char* types[] = {"Counter::Counter"};
const AxiomPluginApi api{AXIOM_PLUGIN_ABI_VERSION, "Counter", types, 1, create, destroy, update, save, load};
}

extern "C" AXIOM_PLUGIN_EXPORT const AxiomPluginApi* AxiomGetPluginApi(uint32_t version) {
    return version == AXIOM_PLUGIN_ABI_VERSION ? &api : nullptr;
}
