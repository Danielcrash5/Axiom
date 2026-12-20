#pragma once

#include <cstddef>
#include <limits>
#include <optional>
#include <string_view>

namespace axiom::reflection {

struct Expose {};
struct ScriptVisible {};
struct InspectorVisible {};

struct Range {
    double min;
    double max;

    consteval Range(double minimum, double maximum) : min(minimum), max(maximum) {
        constexpr auto limit = std::numeric_limits<double>::max();
        if (!(minimum >= -limit && maximum <= limit && minimum < maximum))
            throw "Range requires finite, increasing bounds";
    }
};

// Store text by value so annotations never contain pointers.
struct DisplayName {
    char text[64]{};

    template <std::size_t N>
    consteval DisplayName(const char (&value)[N]) {
        static_assert(N <= sizeof(text), "Reflection display name is too long");
        for (std::size_t i = 0; i < N; ++i) text[i] = value[i];
    }

    constexpr DisplayName() = default;
    constexpr std::string_view View() const { return text; }
};

} // namespace axiom::reflection
