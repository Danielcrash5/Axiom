#pragma once

#include <stddef.h>
#include <stdint.h>

#define AXIOM_PLUGIN_ABI_VERSION 3u
#if defined(_WIN32)
#define AXIOM_PLUGIN_EXPORT __declspec(dllexport)
#else
#define AXIOM_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

// FNV-1a of the qualified type name, matching the host reflection registry.
static inline uint64_t AxiomTypeId(const char* name) {
    uint64_t hash = UINT64_C(14695981039346656037);
    if (!name) return 0;
    while (*name) {
        hash ^= (unsigned char)*name++;
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

typedef enum AxiomValueType {
    AXIOM_BOOL = 1, AXIOM_I32, AXIOM_F32, AXIOM_VEC3, AXIOM_VEC4, AXIOM_QUAT
} AxiomValueType;

typedef struct AxiomValue {
    uint32_t type;
    union { int boolean; int32_t i32; float f32; float vector[4]; } data;
} AxiomValue;

typedef struct AxiomField {
    const char* name;
    uint32_t type;
} AxiomField;

typedef struct AxiomType {
    const char* name;
    const AxiomField* fields;
    size_t fieldCount;
} AxiomType;

typedef struct AxiomFrame AxiomFrame;
typedef enum AxiomModuleKind {
    AXIOM_MODULE_RUNTIME = 1, AXIOM_MODULE_EDITOR = 2
} AxiomModuleKind;
typedef void (*AxiomEntityVisitor)(void* user, uint64_t entity);
typedef struct AxiomHostApi {
    uint32_t abiVersion;
    size_t structSize;
    void (*eachEntity)(const AxiomFrame*, AxiomEntityVisitor, void* user);
    int (*hasComponent)(const AxiomFrame*, uint64_t entity, uint64_t type);
    int (*addComponent)(const AxiomFrame*, uint64_t entity, uint64_t type);
    int (*removeComponent)(const AxiomFrame*, uint64_t entity, uint64_t type);
    int (*readField)(const AxiomFrame*, uint64_t entity, uint64_t type, const char* field, AxiomValue* value);
    int (*writeField)(const AxiomFrame*, uint64_t entity, uint64_t type, const char* field, const AxiomValue* value);
} AxiomHostApi;

struct AxiomFrame {
    void* context;
    void* scene;
    const AxiomHostApi* host;
    double dt;
};

// Frames and callback arguments are borrowed for the duration of the update.
// All callbacks must return normally. Storage is owned by the allocating side.
typedef struct AxiomPluginApi {
    uint32_t abiVersion;
    size_t structSize;
    const char* name;
    uint32_t kind;
    const AxiomType* types;
    size_t typeCount;
    void* (*create)(void);
    void (*destroy)(void* instance);
    int (*start)(void* instance);
    void (*stop)(void* instance);
    int (*update)(void* instance, const AxiomFrame* frame);
    // A null buffer queries the required byte count. Return 0 on failure.
    int (*saveState)(void* instance, void* buffer, size_t* size);
    int (*loadState)(void* instance, const void* buffer, size_t size);
} AxiomPluginApi;

typedef const AxiomPluginApi* (*AxiomGetPluginApiFn)(uint32_t hostVersion);

#ifdef __cplusplus
}
#endif
