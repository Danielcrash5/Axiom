#include <axiom/plugins/PluginManager.h>
#include <axiom/plugins/PluginApi.h>
#include <SDL3/SDL_loadso.h>
#include <SDL3/SDL_error.h>
#include <atomic>
#include <chrono>
#include <unordered_map>
#include <unordered_set>

namespace axiom {
namespace {

struct Module {
    SDL_SharedObject* library = nullptr;
    const AxiomPluginApi* api = nullptr;
    void* instance = nullptr;
    std::filesystem::path shadow;
    std::string name;
    std::vector<std::string> types;

    ~Module() {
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
    std::error_code ec;
    auto temp = std::filesystem::temp_directory_path(ec);
    if (ec) { error = ec.message(); return {}; }
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    module->shadow = temp / ("axiom-plugin-" + std::to_string(stamp) + "-" +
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
    if (!api || api->abiVersion != AXIOM_PLUGIN_ABI_VERSION || !api->name || !*api->name ||
        !api->create || !api->destroy || !api->update || !api->saveState || !api->loadState ||
        (api->typeCount && !api->typeNames)) {
        error = "Invalid plugin API or ABI version";
        return {};
    }
    module->name = api->name;
    std::unordered_set<std::string> names;
    for (size_t i = 0; i < api->typeCount; ++i) {
        const char* name = api->typeNames[i];
        if (!name || !std::string_view(name).starts_with(module->name + "::") ||
            !names.emplace(name).second) {
            error = "Invalid or duplicate plugin type name";
            return {};
        }
        module->types.emplace_back(name);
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
    explicit Impl(reflection::TypeRegistry& registry) : registry(registry) {}
    reflection::TypeRegistry& registry;
    std::unordered_map<std::string, std::unique_ptr<Module>> modules;

    bool validateTypes(const Module& module, bool replacing, std::string& error) const {
        for (const auto& name : module.types) {
            const auto* existing = registry.Find(reflection::MakeTypeId(name));
            if (existing && (!replacing || existing->module != module.registryName() ||
                             existing->qualifiedName != name)) {
                error = "Type ID already registered: " + name;
                return false;
            }
        }
        return true;
    }

    void registerTypes(const Module& module) {
        for (const auto& name : module.types)
            registry.Register({reflection::MakeTypeId(name), name, module.registryName(), {}});
    }
};

PluginManager::PluginManager(reflection::TypeRegistry& registry) : m_impl(std::make_unique<Impl>(registry)) {}
PluginManager::~PluginManager() {
    while (!m_impl->modules.empty()) unload(m_impl->modules.begin()->first);
}

bool PluginManager::load(const std::filesystem::path& library, std::string& error) {
    error.clear();
    auto module = openModule(library, error);
    if (!module) return false;
    if (m_impl->modules.contains(module->name)) { error = "Plugin already loaded"; return false; }
    if (!m_impl->validateTypes(*module, false, error)) return false;
    module->instance = module->api->create();
    if (!module->instance) { error = "Plugin creation failed"; return false; }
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
    if (replacement->name != name) { error = "Plugin name changed"; return false; }
    if (!m_impl->validateTypes(*replacement, true, error)) return false;
    replacement->instance = replacement->api->create();
    if (!replacement->instance || !replacement->api->loadState(replacement->instance, state.data(), state.size())) {
        error = "Plugin could not restore state";
        return false;
    }
    m_impl->registry.RemoveModule(it->second->registryName());
    m_impl->registerTypes(*replacement);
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
    for (auto& [name, module] : m_impl->modules) module->api->update(module->instance, dt);
}

bool PluginManager::saveState(const std::string& name, std::vector<std::byte>& state, std::string& error) const {
    error.clear();
    auto it = m_impl->modules.find(name);
    if (it == m_impl->modules.end()) { error = "Plugin is not loaded"; return false; }
    return snapshot(*it->second, state, error);
}

} // namespace axiom
