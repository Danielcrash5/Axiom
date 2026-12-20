#pragma once

#include <stddef.h>
#include <stdint.h>

#define AXIOM_PLUGIN_ABI_VERSION 1u
#if defined(_WIN32)
#define AXIOM_PLUGIN_EXPORT __declspec(dllexport)
#else
#define AXIOM_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

// All callbacks must return normally. Storage is owned by the allocating side.
typedef struct AxiomPluginApi {
    uint32_t abiVersion;
    const char* name;
    const char* const* typeNames;
    size_t typeCount;
    void* (*create)(void);
    void (*destroy)(void* instance);
    void (*update)(void* instance, double dt);
    // A null buffer queries the required byte count. Return 0 on failure.
    int (*saveState)(void* instance, void* buffer, size_t* size);
    int (*loadState)(void* instance, const void* buffer, size_t size);
} AxiomPluginApi;

typedef const AxiomPluginApi* (*AxiomGetPluginApiFn)(uint32_t hostVersion);

#ifdef __cplusplus
}
#endif
