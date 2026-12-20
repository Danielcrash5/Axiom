#pragma once
#include <axiom/plugins/PluginApi.h>

namespace axiom::plugin_detail {
const char* valueTypeName(uint32_t type);
const AxiomHostApi* hostApi();
}
