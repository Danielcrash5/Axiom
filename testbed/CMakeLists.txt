file(GLOB_RECURSE TESTBED_SOURCES
    CONFIGURE_DEPENDS
    src/*.cpp
)

add_executable(testbed)

target_include_directories(testbed
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link the entry point directly so MinGW can resolve WinMain in GUI builds.
target_sources(testbed PRIVATE ${TESTBED_SOURCES} ${CMAKE_SOURCE_DIR}/axiom/src/EntryPoint.cpp)

axiom_copy_slang(testbed)

# Link Engine
target_link_libraries(testbed
    PRIVATE axiom_engine axiom_scripting
)

# Gleiche PCH wie axiom_engine (axiom/include/axiom/pch.h - nur stabile
# Drittanbieter-Header, siehe dort fuer die Begruendung). testbed war der
# groesste PCH-bluecke Build-Zeit-Verlust bisher: viele eigene Quelldateien,
# aber bisher keine PCH, obwohl es dieselben schweren Header (Vulkan, ImGui,
# flecs, ...) transitiv ueber axiom_engine's Header mehrfach parst.
target_precompile_headers(testbed PRIVATE ${CMAKE_SOURCE_DIR}/axiom/include/axiom/pch.h)


# Output-Verzeichnis und Debug-Verzeichnis
set(TESTBED_RUNTIME_DIR "${CMAKE_BINARY_DIR}/testbed")
set(TESTBED_GAME_ASSET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets")

set_target_properties(testbed PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${TESTBED_RUNTIME_DIR}"
    VS_DEBUGGER_WORKING_DIRECTORY "${TESTBED_RUNTIME_DIR}"
)

target_compile_definitions(testbed PRIVATE
    AXIOM_GAME_ASSET_PATH="${TESTBED_GAME_ASSET_DIR}/"
)

axiom_add_asset_pack(testbed_engine_assets "${TESTBED_RUNTIME_DIR}" "${AXIOM_ENGINE_PACK_NAME}" "${AXIOM_ENGINE_ASSET_DIR}")
add_dependencies(testbed testbed_engine_assets)

# Optional: Win32 Executable ohne Console
if(WIN32 AND NOT AXIOM_ENABLE_CONSOLE_LOG)
    set_target_properties(testbed PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()
