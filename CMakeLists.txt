cmake_minimum_required(VERSION 3.25)
project(Axiom LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(AXIOM_ENABLE_CONSOLE_LOG "Enable console logging" ON)

set(AXIOM_ENGINE_ASSET_DIR "${CMAKE_SOURCE_DIR}/axiom/assets" CACHE PATH "Engine asset directory")
set(AXIOM_ENGINE_PACK_NAME "engine.AxPack" CACHE STRING "Engine asset pack file name")
set(AXIOM_ENGINE_ASSET_PATH "${AXIOM_ENGINE_ASSET_DIR}" CACHE STRING "Engine asset path used by runtime" FORCE)


# Thirdparty Libraries

set(THIRDPARTY_DIR ${CMAKE_SOURCE_DIR}/thirdparty)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(thirdparty/SDL)

add_subdirectory(thirdparty/stb)

set(MZ_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(MZ_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(MZ_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(MZ_ZLIB OFF CACHE BOOL "" FORCE)
set(MZ_BZIP2 OFF CACHE BOOL "" FORCE)
set(MZ_LZMA OFF CACHE BOOL "" FORCE)
set(MZ_ZSTD OFF CACHE BOOL "" FORCE)
set(MZ_OPENSSL OFF CACHE BOOL "" FORCE)
set(MZ_LIBCOMP OFF CACHE BOOL "" FORCE)
set(MZ_PPMD OFF CACHE BOOL "" FORCE)
set(MZ_FETCH_LIBS OFF CACHE BOOL "" FORCE)

#add_subdirectory(tools/packtool)

add_subdirectory(thirdparty/nlohmann_json)

add_subdirectory(thirdparty/cereal)

add_subdirectory(thirdparty/flecs)

add_subdirectory(thirdparty/imgui)
add_subdirectory(thirdparty/googletest EXCLUDE_FROM_ALL)

set(LUNARIS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(LUNARIS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LUNARIS_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
add_subdirectory(thirdparty/Lunaris EXCLUDE_FROM_ALL)


# Engine Projects
add_library(axiom_reflection INTERFACE)
target_include_directories(axiom_reflection INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/axiom/include)
target_compile_features(axiom_reflection INTERFACE cxx_std_26)
target_compile_options(axiom_reflection INTERFACE $<$<COMPILE_LANG_AND_ID:CXX,GNU>:-freflection>)

add_library(axiom_scripting INTERFACE)
target_link_libraries(axiom_scripting INTERFACE axiom_reflection Lunaris::Lunaris)

add_subdirectory(axiom)

enable_testing()

add_executable(axiom_asset_serializer_tests tests/AssetSerializerSmoke.cpp)
target_link_libraries(axiom_asset_serializer_tests PRIVATE axiom_engine_test GTest::gtest_main)
axiom_copy_slang(axiom_asset_serializer_tests)
target_precompile_headers(axiom_asset_serializer_tests PRIVATE axiom/include/axiom/pch.h)

add_executable(axiom_asset_manager_tests tests/AssetManagerSmoke.cpp)
target_link_libraries(axiom_asset_manager_tests PRIVATE axiom_engine_test GTest::gtest_main)
axiom_copy_slang(axiom_asset_manager_tests)
target_precompile_headers(axiom_asset_manager_tests PRIVATE axiom/include/axiom/pch.h)

add_executable(axiom_renderer_tests tests/RendererSmoke.cpp tests/SlangCompilerTests.cpp)
target_link_libraries(axiom_renderer_tests PRIVATE axiom_engine_test GTest::gtest_main)
axiom_copy_slang(axiom_renderer_tests)
target_precompile_headers(axiom_renderer_tests PRIVATE axiom/include/axiom/pch.h)
# Je nur eine Datei - der Gewinn ist hier kleiner als bei testbed/axiom_engine
# (keine wiederholte Parse-Ersparnis ueber viele Dateien), aber nicht null
# und die drei Zeilen kosten nichts.

add_executable(axiom_input_tests tests/InputSystemTests.cpp)
target_link_libraries(axiom_input_tests PRIVATE axiom_engine_test GTest::gtest_main)
axiom_copy_slang(axiom_input_tests)
target_precompile_headers(axiom_input_tests PRIVATE axiom/include/axiom/pch.h)

add_executable(axiom_reflection_tests tests/ReflectionTests.cpp)
target_link_libraries(axiom_reflection_tests PRIVATE axiom_engine_test GTest::gtest_main)

add_executable(axiom_entity_tests tests/EntityTests.cpp)
target_link_libraries(axiom_entity_tests PRIVATE axiom_engine_test GTest::gtest_main)

add_executable(axiom_scripting_tests tests/ScriptingTests.cpp)
add_executable(axiom_gameplay_tests tests/CollectGameTests.cpp)
target_include_directories(axiom_gameplay_tests PRIVATE testbed/include thirdparty/glm)
target_link_libraries(axiom_gameplay_tests PRIVATE GTest::gtest_main)
foreach(version IN ITEMS 1 2 3 4 5 6)
    add_library(axiom_counter_v${version} MODULE tests/plugins/CounterPlugin.cpp)
    target_include_directories(axiom_counter_v${version} PRIVATE axiom/include)
    target_compile_definitions(axiom_counter_v${version} PRIVATE COUNTER_STEP=${version})
endforeach()
add_executable(axiom_plugin_tests tests/PluginTests.cpp)
target_link_libraries(axiom_plugin_tests PRIVATE axiom_engine_test GTest::gtest_main)
target_compile_definitions(axiom_plugin_tests PRIVATE
    COUNTER_V1="$<TARGET_FILE:axiom_counter_v1>"
    COUNTER_V2="$<TARGET_FILE:axiom_counter_v2>"
    COUNTER_V3="$<TARGET_FILE:axiom_counter_v3>"
    COUNTER_V4="$<TARGET_FILE:axiom_counter_v4>"
    COUNTER_V5="$<TARGET_FILE:axiom_counter_v5>"
    COUNTER_V6="$<TARGET_FILE:axiom_counter_v6>")
add_dependencies(axiom_plugin_tests axiom_counter_v1 axiom_counter_v2 axiom_counter_v3 axiom_counter_v4
    axiom_counter_v5 axiom_counter_v6)
target_include_directories(axiom_scripting_tests PRIVATE testbed/include)
target_link_libraries(axiom_scripting_tests PRIVATE axiom_engine_test axiom_scripting GTest::gtest_main)
target_compile_definitions(axiom_scripting_tests PRIVATE
    AXIOM_TEST_SCRIPT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/testbed/assets/scripts/reflection_demo.luau")

include(GoogleTest)
gtest_discover_tests(axiom_asset_serializer_tests)
gtest_discover_tests(axiom_asset_manager_tests)
gtest_discover_tests(axiom_renderer_tests)
gtest_discover_tests(axiom_input_tests)
gtest_discover_tests(axiom_reflection_tests)
gtest_discover_tests(axiom_scripting_tests)
gtest_discover_tests(axiom_entity_tests)
gtest_discover_tests(axiom_gameplay_tests)
gtest_discover_tests(axiom_plugin_tests)

function(axiom_add_asset_pack pack_target output_dir pack_name input_dir)
    if(NOT IS_DIRECTORY "${input_dir}")
        message(FATAL_ERROR "Asset pack input directory does not exist: ${input_dir}")
    endif()

    file(GLOB_RECURSE pack_input_files
        CONFIGURE_DEPENDS
        LIST_DIRECTORIES false
        "${input_dir}/*"
    )

    set(output_file "${output_dir}/${pack_name}")

    add_custom_command(
        OUTPUT "${output_file}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${output_dir}"
        COMMAND ${CMAKE_COMMAND} -E tar cf "${output_file}" --format=zip -- .
        WORKING_DIRECTORY "${input_dir}"
        DEPENDS ${pack_input_files}
        VERBATIM
    )
    add_custom_target(${pack_target} DEPENDS "${output_file}")
endfunction()

add_subdirectory(testbed)
