#include "PluginEcs.h"
#include <axiom/ecs/Entity.h>
#include <axiom/reflection/Reflection.h>
#include <cstring>
#include <unordered_map>

namespace axiom::plugin_detail {

const char* valueTypeName(uint32_t type) {
    switch (type) {
        case AXIOM_BOOL: return "bool";
        case AXIOM_I32: return "i32";
        case AXIOM_F32: return "f32";
        case AXIOM_VEC3: return "vec3";
        case AXIOM_VEC4: return "vec4";
        case AXIOM_QUAT: return "quat";
        default: return nullptr;
    }
}

namespace {
using Fields = std::unordered_map<std::string, AxiomValue>;
struct PluginComponents {
    std::unordered_map<reflection::TypeId, Fields> values;
};
using Builtins = std::tuple<TransformComponent, QuadRendererComponent, CircleRendererComponent, CameraComponent>;

template <typename T> constexpr uint32_t valueType() {
    if constexpr (std::is_same_v<T, bool>) return AXIOM_BOOL;
    else if constexpr (std::is_same_v<T, int32_t>) return AXIOM_I32;
    else if constexpr (std::is_same_v<T, float>) return AXIOM_F32;
    else if constexpr (std::is_same_v<T, glm::vec3>) return AXIOM_VEC3;
    else if constexpr (std::is_same_v<T, glm::vec4>) return AXIOM_VEC4;
    else if constexpr (std::is_same_v<T, glm::quat>) return AXIOM_QUAT;
    else return 0;
}

template <typename T> bool transfer(T& field, AxiomValue& value, bool write) {
    constexpr auto type = valueType<T>();
    if constexpr (!type) return false;
    else {
        if (write && value.type != type) return false;
        if (!write) value.type = type;
        if constexpr (type == AXIOM_BOOL) {
            if (write) field = value.data.boolean != 0; else value.data.boolean = field;
        } else if constexpr (type == AXIOM_I32) {
            if (write) field = value.data.i32; else value.data.i32 = field;
        } else if constexpr (type == AXIOM_F32) {
            if (write) field = value.data.f32; else value.data.f32 = field;
        } else {
            constexpr int count = type == AXIOM_VEC3 ? 3 : 4;
            if constexpr (type == AXIOM_QUAT) {
                if (write) field = glm::quat(value.data.vector[3], value.data.vector[0], value.data.vector[1], value.data.vector[2]);
                else { value.data.vector[0] = field.x; value.data.vector[1] = field.y;
                       value.data.vector[2] = field.z; value.data.vector[3] = field.w; }
            } else {
                for (int i = 0; i < count; ++i)
                    if (write) field[i] = value.data.vector[i]; else value.data.vector[i] = field[i];
            }
        }
        return true;
    }
}

template <typename F> bool builtin(uint64_t id, F&& operation) {
    bool result = false;
    [&]<typename... T>(std::tuple<T...>*) {
        ((id == reflection::MakeTypeId(std::string("Axiom::") + std::string(reflection::TypeName<T>()))
              ? (result = operation.template operator()<T>(), true) : false) || ...);
    }(static_cast<Builtins*>(nullptr));
    return result;
}

Entity resolve(const AxiomFrame* frame, uint64_t id) {
    return frame && frame->scene ? static_cast<Scene*>(frame->scene)->findEntity(id) : Entity{};
}

const reflection::TypeDescription* pluginType(const AxiomFrame* frame, uint64_t id) {
    if (!frame || !frame->context) return nullptr;
    const auto* type = static_cast<reflection::TypeRegistry*>(frame->context)->Find(id);
    return type && type->module.starts_with("Plugin:") ? type : nullptr;
}

void eachEntity(const AxiomFrame* frame, AxiomEntityVisitor visitor, void* user) {
    if (!frame || !frame->scene || !visitor) return;
    try {
        for (const auto& entity : static_cast<Scene*>(frame->scene)->getAllEntities())
            visitor(user, entity->getId());
    } catch (const std::exception&) {}
}

int hasComponent(const AxiomFrame* frame, uint64_t id, uint64_t type) {
    try {
        auto entity = resolve(frame, id);
        if (!entity) return 0;
        bool foundBuiltin = false;
        bool present = builtin(type, [&]<typename T> {
            foundBuiltin = true;
            return entity.hasComponent<T>();
        });
        if (foundBuiltin) return present;
        return pluginType(frame, type) && entity.hasComponent<PluginComponents>() &&
               entity.getComponent<PluginComponents>().values.contains(type);
    } catch (const std::exception&) { return 0; }
}

int addComponent(const AxiomFrame* frame, uint64_t id, uint64_t type) {
    try {
        auto entity = resolve(frame, id);
        if (!entity) return 0;
        bool present = builtin(type, [&]<typename T> {
            if (!entity.hasComponent<T>()) entity.addComponent<T>();
            return true;
        });
        if (present) return 1;
        const auto* description = pluginType(frame, type);
        if (!description) return 0;
        if (!entity.hasComponent<PluginComponents>()) entity.addComponent<PluginComponents>();
        auto& values = entity.getComponent<PluginComponents>().values;
        auto existing = values.find(type);
        Fields fields;
        for (const auto& field : description->members) {
            AxiomValue value{};
            for (uint32_t t = AXIOM_BOOL; t <= AXIOM_QUAT; ++t)
                if (field.type == valueTypeName(t)) value.type = t;
            if (existing != values.end()) {
                auto previous = existing->second.find(field.name);
                if (previous != existing->second.end() && previous->second.type == value.type)
                    value = previous->second;
            }
            fields.emplace(field.name, value);
        }
        values.insert_or_assign(type, std::move(fields));
        return 1;
    } catch (const std::exception&) { return 0; }
}

int removeComponent(const AxiomFrame* frame, uint64_t id, uint64_t type) {
    try {
        auto entity = resolve(frame, id);
        if (!entity) return 0;
        bool removed = builtin(type, [&]<typename T> {
            if (!entity.hasComponent<T>()) return false;
            entity.removeComponent<T>();
            return true;
        });
        if (removed) return 1;
        if (!pluginType(frame, type) || !entity.hasComponent<PluginComponents>()) return 0;
        return entity.getComponent<PluginComponents>().values.erase(type) != 0;
    } catch (const std::exception&) { return 0; }
}

int fieldAccess(const AxiomFrame* frame, uint64_t id, uint64_t type, const char* name, AxiomValue* value, bool write) {
    if (!name || !value) return 0;
    try {
        auto entity = resolve(frame, id);
        if (!entity) return 0;
        bool foundBuiltin = false;
        bool result = builtin(type, [&]<typename T> {
            foundBuiltin = true;
            if (!entity.hasComponent<T>()) return false;
            bool accessed = false;
            auto& component = entity.getComponent<T>();
            reflection::VisitExposedConstants<T, reflection::Visibility::Script>(
                [&]<typename, auto Pointer>(std::string_view field, reflection::DisplayName) {
                    if constexpr (std::is_member_object_pointer_v<decltype(Pointer)>)
                        if (field == name) accessed = transfer(component.*Pointer, *value, write);
                });
            return accessed;
        });
        if (foundBuiltin) return result;
        const auto* description = pluginType(frame, type);
        if (!description || !entity.hasComponent<PluginComponents>()) return 0;
        auto declared = std::find_if(description->members.begin(), description->members.end(),
                                     [&](const auto& field) { return field.name == name; });
        if (declared == description->members.end()) return 0;
        auto& components = entity.getComponent<PluginComponents>().values;
        auto component = components.find(type);
        if (component == components.end()) return 0;
        auto field = component->second.find(name);
        if (field == component->second.end()) return 0;
        if (!valueTypeName(field->second.type) ||
            declared->type != valueTypeName(field->second.type)) return 0;
        if (write) {
            if (value->type != field->second.type) return 0;
            field->second = *value;
        } else *value = field->second;
        return 1;
    } catch (const std::exception&) { return 0; }
}

int readField(const AxiomFrame* f, uint64_t e, uint64_t t, const char* n, AxiomValue* v) {
    return fieldAccess(f, e, t, n, v, false);
}
int writeField(const AxiomFrame* f, uint64_t e, uint64_t t, const char* n, const AxiomValue* v) {
    if (!v) return 0;
    auto copy = *v;
    return fieldAccess(f, e, t, n, &copy, true);
}
}

const AxiomHostApi* hostApi() {
    static const AxiomHostApi api{AXIOM_PLUGIN_ABI_VERSION, sizeof(AxiomHostApi),
        eachEntity, hasComponent, addComponent, removeComponent, readField, writeField};
    return &api;
}

} // namespace axiom::plugin_detail
