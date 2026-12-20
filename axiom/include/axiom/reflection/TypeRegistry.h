#pragma once

#include <axiom/reflection/Annotations.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace axiom::reflection {

using TypeId = std::uint64_t;

// The caller supplies a stable, module-qualified name, for example Game::Player.
constexpr TypeId MakeTypeId(std::string_view qualifiedName) {
    TypeId hash = 14695981039346656037ull;
    for (unsigned char c : qualifiedName) {
        hash ^= c;
        hash *= 1099511628211ull;
    }
    return hash;
}

enum class MemberKind { Field, Function };

struct MemberDescription {
    std::string name;
    std::string displayName;
    std::string type;
    std::string declaringType;
    MemberKind kind;
    std::optional<Range> range;
};

struct TypeDescription {
    TypeId id;
    std::string qualifiedName;
    std::string module;
    std::vector<MemberDescription> members;
};

// Descriptions own their data. No pointers into a module are retained here.
class TypeRegistry {
public:
    bool Register(TypeDescription description) {
        if (description.qualifiedName.empty() ||
            description.id != MakeTypeId(description.qualifiedName)) {
            return false;
        }
        const auto id = description.id;
        return m_types.emplace(id, std::move(description)).second;
    }

    const TypeDescription* Find(TypeId id) const {
        const auto it = m_types.find(id);
        return it == m_types.end() ? nullptr : &it->second;
    }

    void RemoveModule(std::string_view module) {
        const std::string moduleName(module);
        std::erase_if(m_types, [&moduleName](const auto& entry) {
            return entry.second.module == moduleName;
        });
    }

private:
    std::unordered_map<TypeId, TypeDescription> m_types;
};

} // namespace axiom::reflection
