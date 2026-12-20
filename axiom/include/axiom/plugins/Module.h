#pragma once

#include <axiom/plugins/PluginApi.h>
#include <new>

namespace axiom::plugins {

// Derive inside the module. The exported interface remains the C ABI.
class Module {
public:
    bool onStart() { return true; }
    void onStop() {}
    void onUpdate(const AxiomFrame&) {}
    bool saveState(void*, size_t* size) { if (!size) return false; *size = 0; return true; }
    bool loadState(const void*, size_t size) { return size == 0; }
};

template <typename T>
struct ModuleExports {
    static void* create() { try { return new T; } catch (...) { return nullptr; } }
    static void destroy(void* p) { delete static_cast<T*>(p); }
    static int start(void* p) { try { return static_cast<T*>(p)->onStart(); } catch (...) { return 0; } }
    static void stop(void* p) { try { static_cast<T*>(p)->onStop(); } catch (...) {} }
    static int update(void* p, const AxiomFrame* frame) {
        if (!frame) return 0;
        try { static_cast<T*>(p)->onUpdate(*frame); return 1; } catch (...) { return 0; }
    }
    static int save(void* p, void* buffer, size_t* size) {
        try { return static_cast<T*>(p)->saveState(buffer, size); } catch (...) { return 0; }
    }
    static int load(void* p, const void* buffer, size_t size) {
        try { return static_cast<T*>(p)->loadState(buffer, size); } catch (...) { return 0; }
    }
};

template <typename T>
AxiomPluginApi makeModuleApi(const char* name, AxiomModuleKind kind, const AxiomType* types = nullptr,
                             size_t count = 0) {
    using E = ModuleExports<T>;
    return {AXIOM_PLUGIN_ABI_VERSION, sizeof(AxiomPluginApi), name, static_cast<uint32_t>(kind),
            types, count, E::create, E::destroy, E::start, E::stop, E::update, E::save, E::load};
}

} // namespace axiom::plugins
