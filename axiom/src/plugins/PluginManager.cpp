#include <axiom/plugins/PluginManager.h>
#include <axiom/plugins/PluginApi.h>
#include "PluginEcs.h"
#include <SDL3/SDL_loadso.h>
#include <SDL3/SDL_error.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace axiom {
namespace {

struct FileStamp {
    std::filesystem::file_time_type time;
    std::uintmax_t size;
    bool operator==(const FileStamp&) const = default;
};

std::optional<FileStamp> stamp(const std::filesystem::path& path) {
    std::error_code ec;
    auto time = std::filesystem::last_write_time(path, ec);
    if (ec) return {};
    auto size = std::filesystem::file_size(path, ec);
    if (ec) return {};
    return FileStamp{time, size};
}

struct Module {
    SDL_SharedObject* library = nullptr;
    const AxiomPluginApi* api = nullptr;
    void* instance = nullptr;
    std::filesystem::path shadow, source;
    std::string name;
    std::vector<reflection::TypeDescription> types;
    bool autoReload = false;
    bool started = false;
    bool failed = false;
    std::optional<FileStamp> accepted, pending;
    std::chrono::steady_clock::time_point pendingSince{};

    ~Module() {
        if (started) api->stop(instance);
        if (instance) api->destroy(instance);
        if (library) SDL_UnloadObject(library);
        std::error_code ignored;
        if (!shadow.empty()) std::filesystem::remove(shadow, ignored);
    }
    std::string registryName() const { return "Plugin:" + name; }
};

std::unique_ptr<Module> openModule(const std::filesystem::path& path, std::string& error) {
    static std::atomic_uint64_t sequence = 0;
    auto module = std::make_unique<Module>();
    module->source = path;
    module->accepted = stamp(path);
    std::error_code ec;
    auto temp = std::filesystem::temp_directory_path(ec);
    if (ec) { error = ec.message(); return {}; }
    const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    module->shadow = temp / ("axiom-plugin-" + std::to_string(now) + "-" +
                              std::to_string(sequence++) + path.extension().string());
    if (!std::filesystem::copy_file(path, module->shadow, std::filesystem::copy_options::none, ec)) {
        error = "Cannot copy plugin: " + ec.message();
        module->shadow.clear();
        return {};
    }
    module->library = SDL_LoadObject(module->shadow.string().c_str());
    if (!module->library) { error = SDL_GetError(); return {}; }
    auto entry = reinterpret_cast<AxiomGetPluginApiFn>(SDL_LoadFunction(module->library, "AxiomGetPluginApi"));
    if (!entry) { error = SDL_GetError(); return {}; }
    module->api = entry(AXIOM_PLUGIN_ABI_VERSION);
    const auto* api = module->api;
    if (!api || api->abiVersion != AXIOM_PLUGIN_ABI_VERSION || api->structSize < sizeof(AxiomPluginApi) ||
        !api->name || !*api->name ||
        std::string_view(api->name) == "Axiom" ||
        (api->kind != AXIOM_MODULE_RUNTIME && api->kind != AXIOM_MODULE_EDITOR) ||
        !api->create || !api->destroy || !api->start || !api->stop || !api->update || !api->saveState || !api->loadState ||
        (api->typeCount && !api->types)) {
        error = "Invalid plugin API or ABI version";
        return {};
    }
    module->name = api->name;
    std::unordered_set<std::string> names;
    std::unordered_set<uint64_t> ids;
    for (size_t i = 0; i < api->typeCount; ++i) {
        const auto& type = api->types[i];
        const char* name = type.name;
        if (!name || !std::string_view(name).starts_with(module->name + "::") ||
            std::string_view(name).size() == module->name.size() + 2 ||
            !names.emplace(name).second || !ids.emplace(reflection::MakeTypeId(name)).second ||
            (type.fieldCount && !type.fields)) {
            error = "Invalid or duplicate plugin type";
            return {};
        }
        reflection::TypeDescription desc{reflection::MakeTypeId(name), name, module->registryName(), {}};
        std::unordered_set<std::string> fields;
        for (size_t j = 0; j < type.fieldCount; ++j) {
            const auto& field = type.fields[j];
            const char* fieldType = plugin_detail::valueTypeName(field.type);
            if (!field.name || !*field.name || !fieldType || !fields.emplace(field.name).second) {
                error = "Invalid or duplicate plugin field";
                return {};
            }
            desc.members.push_back({field.name, field.name, fieldType, name, reflection::MemberKind::Field, {}});
        }
        module->types.push_back(std::move(desc));
    }
    return module;
}

bool snapshot(const Module& module, std::vector<std::byte>& state, std::string& error) {
    size_t size = 0;
    if (!module.api->saveState(module.instance, nullptr, &size)) {
        error = "Plugin could not report state size";
        return false;
    }
    std::vector<std::byte> bytes(size);
    if (size && (!module.api->saveState(module.instance, bytes.data(), &size) || size > bytes.size())) {
        error = "Plugin could not save state";
        return false;
    }
    bytes.resize(size);
    state = std::move(bytes);
    return true;
}
}

struct PluginManager::Impl {
    explicit Impl(reflection::TypeRegistry& registry, bool editorHost) : registry(registry), editorHost(editorHost) {}
    reflection::TypeRegistry& registry;
    bool editorHost;
    std::unordered_map<std::string, std::unique_ptr<Module>> modules;
    std::vector<std::string> errors;

    bool validateTypes(const Module& module, bool replacing, std::string& error) const {
        for (const auto& type : module.types) {
            const auto* existing = registry.Find(type.id);
            if (existing && (!replacing || existing->module != module.registryName() ||
                             existing->qualifiedName != type.qualifiedName)) {
                error = "Type ID already registered: " + type.qualifiedName;
                return false;
            }
        }
        return true;
    }
    void registerTypes(const Module& module) {
        for (const auto& type : module.types) registry.Register(type);
    }
    bool accepts(const Module& module, std::string& error) const {
        if (!editorHost && module.api->kind == AXIOM_MODULE_EDITOR) {
            error = "Editor module cannot be loaded by a runtime host";
            return false;
        }
        return true;
    }
    static bool start(Module& module, std::string& error) {
        if (!module.api->start(module.instance)) { error = "Plugin startup failed"; return false; }
        module.started = true;
        return true;
    }
    void update(const AxiomFrame& frame) {
        for (auto& [name, module] : modules) {
            if (module->failed) continue;
            if (!module->api->update(module->instance, &frame)) {
                module->failed = true;
                errors.push_back(name + ": update failed");
            }
        }
    }
    static bool sameSchema(const Module& a, const Module& b) {
        if (a.types.size() != b.types.size()) return false;
        for (const auto& type : a.types) {
            auto it = std::find_if(b.types.begin(), b.types.end(), [&](const auto& other) {
                return type.qualifiedName == other.qualifiedName;
            });
            if (it == b.types.end() || type.members.size() != it->members.size()) return false;
            for (const auto& field : type.members)
                if (std::none_of(it->members.begin(), it->members.end(), [&](const auto& other) {
                    return field.name == other.name && field.type == other.type;
                })) return false;
        }
        return true;
    }
};

PluginManager::PluginManager(reflection::TypeRegistry& registry, bool editorHost)
    : m_impl(std::make_unique<Impl>(registry, editorHost)) {}
PluginManager::~PluginManager() {
    while (!m_impl->modules.empty()) unload(m_impl->modules.begin()->first);
}

bool PluginManager::load(const std::filesystem::path& library, std::string& error) {
    error.clear();
    auto module = openModule(library, error);
    if (!module) return false;
    if (!m_impl->accepts(*module, error)) return false;
    if (m_impl->modules.contains(module->name)) { error = "Plugin already loaded"; return false; }
    if (!m_impl->validateTypes(*module, false, error)) return false;
    module->instance = module->api->create();
    if (!module->instance) { error = "Plugin creation failed"; return false; }
    if (!Impl::start(*module, error)) return false;
    m_impl->registerTypes(*module);
    const auto name = module->name;
    m_impl->modules.emplace(name, std::move(module));
    return true;
}

bool PluginManager::reload(const std::string& name, const std::filesystem::path& library, std::string& error) {
    error.clear();
    auto it = m_impl->modules.find(name);
    if (it == m_impl->modules.end()) { error = "Plugin is not loaded"; return false; }
    std::vector<std::byte> state;
    if (!snapshot(*it->second, state, error)) return false;
    auto replacement = openModule(library, error);
    if (!replacement) return false;
    if (!m_impl->accepts(*replacement, error)) return false;
    if (replacement->name != name) { error = "Plugin name changed"; return false; }
    if (replacement->api->kind != it->second->api->kind) { error = "Plugin kind changed"; return false; }
    if (!Impl::sameSchema(*it->second, *replacement)) {
        error = "Plugin component schema changed; migrate component data before reloading";
        return false;
    }
    if (!m_impl->validateTypes(*replacement, true, error)) return false;
    replacement->instance = replacement->api->create();
    if (!replacement->instance || !replacement->api->loadState(replacement->instance, state.data(), state.size())) {
        error = "Plugin could not restore state";
        return false;
    }
    if (!Impl::start(*replacement, error)) return false;
    m_impl->registry.RemoveModule(it->second->registryName());
    m_impl->registerTypes(*replacement);
    replacement->autoReload = it->second->autoReload;
    it->second = std::move(replacement);
    return true;
}

bool PluginManager::unload(const std::string& name) {
    auto it = m_impl->modules.find(name);
    if (it == m_impl->modules.end()) return false;
    m_impl->registry.RemoveModule(it->second->registryName());
    m_impl->modules.erase(it);
    return true;
}

void PluginManager::update(double dt) {
    pollChanges();
    AxiomFrame frame{&m_impl->registry, nullptr, plugin_detail::hostApi(), dt};
    m_impl->update(frame);
}

void PluginManager::update(Scene& scene, double dt) {
    pollChanges();
    AxiomFrame frame{&m_impl->registry, &scene, plugin_detail::hostApi(), dt};
    m_impl->update(frame);
}

void PluginManager::setAutoReload(const std::string& name, bool enabled) {
    auto it = m_impl->modules.find(name);
    if (it == m_impl->modules.end()) return;
    auto& module = *it->second;
    module.autoReload = enabled;
    module.accepted = stamp(module.source);
    module.pending.reset();
}

void PluginManager::pollChanges() {
    std::vector<std::string> changed;
    for (auto& [name, module] : m_impl->modules) {
        if (!module->autoReload) continue;
        auto current = stamp(module->source);
        if (!current || current == module->accepted) {
            module->pending.reset();
        } else if (current == module->pending) {
            if (std::chrono::steady_clock::now() - module->pendingSince >= std::chrono::milliseconds(200)) {
                module->accepted = current;
                changed.push_back(name);
            }
        } else {
            module->pending = current;
            module->pendingSince = std::chrono::steady_clock::now();
        }
    }
    for (const auto& name : changed) {
        auto path = m_impl->modules.at(name)->source;
        std::string error;
        if (!reload(name, path, error)) m_impl->errors.push_back(name + ": " + error);
    }
}

std::vector<std::string> PluginManager::takeErrors() {
    return std::exchange(m_impl->errors, {});
}

bool PluginManager::saveState(const std::string& name, std::vector<std::byte>& state, std::string& error) const {
    error.clear();
    auto it = m_impl->modules.find(name);
    if (it == m_impl->modules.end()) { error = "Plugin is not loaded"; return false; }
    return snapshot(*it->second, state, error);
}

} // namespace axiom
