#pragma once

#include <axiom/reflection/TypeRegistry.h>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace axiom {

// Owns loaded modules and their instances. Use on the engine thread.
class PluginManager {
public:
    explicit PluginManager(reflection::TypeRegistry& registry);
    ~PluginManager();
    PluginManager(const PluginManager&) = delete;
    PluginManager& operator=(const PluginManager&) = delete;

    bool load(const std::filesystem::path& library, std::string& error);
    bool reload(const std::string& name, const std::filesystem::path& library, std::string& error);
    bool unload(const std::string& name);
    void update(double dt);
    bool saveState(const std::string& name, std::vector<std::byte>& state, std::string& error) const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace axiom
