# Frogger Beyond, the native Linux build: the recompiled code and the SDK runtime with an SDL3 window, the Vulkan
# renderer and SDL3 sound in place of the Windows parts (linux/*.cpp). Needs clang, and either the game's
# default.xbe in ../assets (it is recompiled here) or the recompiled code already in ../generated/game.
# linux/build.sh runs it; see linux/README.md.
cmake_minimum_required(VERSION 3.25)
project(frogger_beyond_linux LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "This is the Linux build; on Windows use the CMakeLists.txt one folder up (build.bat).")
endif()
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "Build with clang (-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++): the recompiled code needs it.")
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE OFF)

get_filename_component(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
set(SDK ${ROOT}/sdk)
set(RT ${SDK}/runtime)
set(GEN ${ROOT}/generated/game)
# recompile the game here when its code is not there yet (or -DFROGGER_RECOMPILE=ON): needs assets/default.xbe
if(NOT DEFINED FROGGER_RECOMPILE)
    if(EXISTS ${GEN}/x86_func_mapping.cpp)
        set(FROGGER_RECOMPILE OFF)
    else()
        set(FROGGER_RECOMPILE ON)
    endif()
endif()
set(FROGGER_RECOMPILE ${FROGGER_RECOMPILE} CACHE BOOL "Recompile assets/default.xbe into generated/game")
if(FROGGER_RECOMPILE AND NOT EXISTS ${ROOT}/assets/default.xbe)
    message(FATAL_ERROR "No game to recompile: put your copy's default.xbe in ${ROOT}/assets (see linux/README.md).")
endif()

include(FetchContent)
FetchContent_Declare(tomlplusplus GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git GIT_TAG v3.4.0 GIT_SHALLOW TRUE)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.93.0 GIT_SHALLOW TRUE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_RENDER OFF CACHE BOOL "" FORCE)
set(SDL_GPU OFF CACHE BOOL "" FORCE)
set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
set(SDL_ASSERTIONS release CACHE STRING "" FORCE)
FetchContent_Declare(SDL3 GIT_REPOSITORY https://github.com/libsdl-org/SDL.git GIT_TAG release-3.4.20 GIT_SHALLOW TRUE)
set(ENABLE_HLSL ON CACHE BOOL "" FORCE)
foreach(opt ENABLE_OPT ENABLE_GLSLANG_BINARIES ENABLE_SPVREMAPPER ENABLE_CTEST GLSLANG_TESTS BUILD_EXTERNAL)
    set(${opt} OFF CACHE BOOL "" FORCE)
endforeach()
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glslang GIT_REPOSITORY https://github.com/KhronosGroup/glslang.git GIT_TAG 16.6.0 GIT_SHALLOW TRUE)
set(SPIRV_SKIP_TESTS ON CACHE BOOL "" FORCE)
set(SPIRV_SKIP_EXECUTABLES ON CACHE BOOL "" FORCE)
set(SPIRV_WERROR OFF CACHE BOOL "" FORCE)
set(SPIRV_TOOLS_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(SKIP_SPIRV_TOOLS_INSTALL ON CACHE BOOL "" FORCE)
set(SPIRV_HEADERS_SKIP_EXAMPLES ON CACHE BOOL "" FORCE)
set(SPIRV_HEADERS_SKIP_INSTALL ON CACHE BOOL "" FORCE)
FetchContent_Declare(SPIRV-Headers GIT_REPOSITORY https://github.com/KhronosGroup/SPIRV-Headers.git
                     GIT_TAG 496543121ce6419f23d6fa5d7194ba66c36212d2)
FetchContent_Declare(SPIRV-Tools GIT_REPOSITORY https://github.com/KhronosGroup/SPIRV-Tools.git
                     GIT_TAG ef96ed763b43b59b33b31b362f09a02b729fa1c9)
FetchContent_MakeAvailable(SPIRV-Headers)
set(SPIRV-Headers_SOURCE_DIR ${spirv-headers_SOURCE_DIR})
FetchContent_MakeAvailable(tomlplusplus imgui SDL3 SPIRV-Tools glslang)
if(FROGGER_RECOMPILE)
    set(ZYDIS_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
    set(ZYDIS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(ZYDIS_BUILD_DOXYGEN OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(zydis GIT_REPOSITORY https://github.com/zyantific/zydis.git GIT_TAG v4.1.1 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(zydis)
endif()
if(TARGET SPIRV-Tools-shared)
    set_target_properties(SPIRV-Tools-shared PROPERTIES EXCLUDE_FROM_ALL TRUE)
endif()

# the runtime without its Windows-only parts: linux/*.cpp stand in for them
file(GLOB RUNTIME_SOURCES ${RT}/*/*.cpp)
list(FILTER RUNTIME_SOURCES EXCLUDE REGEX
     "/app/(main|splash|handover|netplay_window|discord|system_info)\\.cpp$|/gpu/(d3d12|upscale)\\.cpp$|/audio/xaudio2\\.cpp$")
file(GLOB LINUX_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
file(GLOB GAME_SOURCES ${ROOT}/src/*/*.cpp)
# the recompiled code: as many files as config/game.toml's partitions
file(STRINGS ${ROOT}/config/game.toml GAME_PARTITIONS REGEX "^partitions *=")
string(REGEX MATCH "[0-9]+" GAME_PARTITIONS "${GAME_PARTITIONS}")
math(EXPR last "${GAME_PARTITIONS} - 1")
set(GEN_SOURCES ${GEN}/x86_func_mapping.cpp)
foreach(i RANGE ${last})
    list(APPEND GEN_SOURCES ${GEN}/x86_recomp.${i}.cpp)
endforeach()
if(FROGGER_RECOMPILE)
    file(GLOB RECOMP_SOURCES ${SDK}/tools/recomp/*.cpp)
    add_executable(xbe_recomp ${RECOMP_SOURCES})
    target_include_directories(xbe_recomp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/compat ${RT} ${SDK}/tools/recomp)
    target_link_libraries(xbe_recomp PRIVATE Zydis tomlplusplus::tomlplusplus)
    file(GLOB configs ${ROOT}/config/*.toml ${SDK}/xdk/*/*.toml)
    add_custom_command(
        OUTPUT ${GEN}/codegen.stamp
        BYPRODUCTS ${GEN_SOURCES} ${GEN}/x86_recomp_shared.h ${GEN}/image_symbols.h
        COMMAND xbe_recomp config/game.toml --xdk ${SDK}/xdk
        COMMAND ${CMAKE_COMMAND} -E touch ${GEN}/codegen.stamp
        DEPENDS xbe_recomp ${configs} ${ROOT}/assets/default.xbe
        WORKING_DIRECTORY ${ROOT}
        COMMENT "Recompiling default.xbe"
        VERBATIM)
    add_custom_target(recompile DEPENDS ${GEN}/codegen.stamp)
    set_source_files_properties(${GEN_SOURCES} PROPERTIES GENERATED TRUE)
endif()
set_source_files_properties(${GEN_SOURCES} PROPERTIES
    COMPILE_OPTIONS "-O2;-g0;-w;-fno-strict-aliasing")
set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp)
set_source_files_properties(${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp PROPERTIES COMPILE_DEFINITIONS IMGUI_IMPL_VULKAN_NO_PROTOTYPES)

# the xbe's SHA-1 (the program checks the game it is given is the release it was made from): from assets/default.xbe
# when it is there, else -DXBE_SHA1=<hash>, else the USA release's
if(NOT XBE_SHA1)
    if(EXISTS ${ROOT}/assets/default.xbe)
        file(SHA1 ${ROOT}/assets/default.xbe XBE_SHA1)
    else()
        set(XBE_SHA1 "5f8f84428f76db8061a535a9ba82675969a66673")
    endif()
endif()
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/xbe_hash.cpp CONTENT "extern const char kImageSha1[] = \"${XBE_SHA1}\";\n")

add_executable(FroggerBeyond ${RUNTIME_SOURCES} ${LINUX_SOURCES} ${GAME_SOURCES} ${GEN_SOURCES} ${IMGUI_SOURCES}
               ${CMAKE_CURRENT_BINARY_DIR}/xbe_hash.cpp)
# compat first: its windows.h and the other Win32 names the shared sources use
target_include_directories(FroggerBeyond PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/compat ${CMAKE_CURRENT_SOURCE_DIR} ${ROOT}/src ${RT} ${GEN}
                           ${SDK}/third_party/vma ${glslang_SOURCE_DIR} ${spirv-tools_SOURCE_DIR}/include)
target_include_directories(FroggerBeyond SYSTEM PRIVATE ${imgui_SOURCE_DIR} ${SDK}/third_party/vulkan/include ${sdl3_SOURCE_DIR}/include)
target_compile_options(FroggerBeyond PRIVATE -march=x86-64-v2 -fno-strict-aliasing -Wno-nonportable-include-path)
target_compile_definitions(FroggerBeyond PRIVATE XBE_LINUX=1)
target_link_libraries(FroggerBeyond PRIVATE tomlplusplus::tomlplusplus SDL3::SDL3-static glslang::glslang glslang::SPIRV
                      glslang::glslang-default-resource-limits SPIRV-Tools-opt SPIRV-Tools-static pthread dl)
# the C++ runtime inside the program: it runs on a distribution with an older libstdc++
target_link_options(FroggerBeyond PRIVATE -static-libstdc++ -static-libgcc)
if(FROGGER_RECOMPILE)
    add_dependencies(FroggerBeyond recompile)
endif()
# the port's own menu label art beside the program, where it looks for it
add_custom_command(TARGET FroggerBeyond POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${ROOT}/textures/replace $<TARGET_FILE_DIR:FroggerBeyond>/textures/replace)
