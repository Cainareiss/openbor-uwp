cmake_minimum_required(VERSION 3.25)
project(OpenBOR-UWP LANGUAGES C CXX)
if(NOT CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
    message(FATAL_ERROR "Configure with -DCMAKE_SYSTEM_NAME=WindowsStore")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(WINAPI_FAMILY=WINAPI_FAMILY_APP)
find_package(SDL2 CONFIG REQUIRED)
find_package(PNG REQUIRED)
find_package(Vorbis CONFIG REQUIRED)
set(ENGINE "${CMAKE_CURRENT_LIST_DIR}/../engine")
include(sources.cmake)
configure_file(version.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/version.h" @ONLY)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS es.tsv generate_catalog.py)
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/generate_catalog.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/es.tsv" "${CMAKE_CURRENT_BINARY_DIR}/generated/spanish.inc"
    COMMAND_ERROR_IS_FATAL ANY)
add_library(openbor-core STATIC ${OPENBOR_CORE_SOURCES})
target_compile_definitions(openbor-core PRIVATE
    SDL=1 WIN=1 UWP=1 NO_RAM_DEBUGGER OV_EXCLUDE_STATIC_CALLBACKS
    _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
target_include_directories(openbor-core PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/generated" "${ENGINE}" "${ENGINE}/source"
    "${ENGINE}/sdl" "${ENGINE}/uwp")
foreach(subdir adpcmlib gamelib gfxlib openborscript pnglib preprocessorlib
               ramlib randlib scriptlib webmlib)
    target_include_directories(openbor-core PRIVATE "${ENGINE}/source/${subdir}")
endforeach()
target_compile_options(openbor-core PRIVATE "/FI${ENGINE}/uwp/uwp_compat.h")
target_link_libraries(openbor-core PUBLIC SDL2::SDL2 PNG::PNG Vorbis::vorbisfile)
find_package(ZLIB REQUIRED)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/font/atlas.z" FONT_HEX HEX)
string(REGEX REPLACE "(..)" "0x\\1," FONT_BYTES "${FONT_HEX}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/atlas.inc" "${FONT_BYTES}")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/branding/mark.rgba.z" MARK_HEX HEX)
string(REGEX REPLACE "(..)" "0x\\1," MARK_BYTES "${MARK_HEX}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/mark.inc" "${MARK_BYTES}")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/branding/beyond.rgb.z" BEYOND_HEX HEX)
string(REGEX REPLACE "(..)" "0x\\1," BEYOND_BYTES "${BEYOND_HEX}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/generated/beyond.inc" "${BEYOND_BYTES}")
add_executable(OpenBOR-UWP WIN32 uwp_entry.cpp uwp_memory.cpp launcher.cpp gamepads.cpp library.cpp pak_check.cpp Package.appxmanifest)
target_include_directories(OpenBOR-UWP PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_options(OpenBOR-UWP PRIVATE /utf-8)
target_compile_definitions(OpenBOR-UWP PRIVATE SDL_MAIN_HANDLED NOMINMAX)
target_include_directories(OpenBOR-UWP PRIVATE "${ENGINE}/uwp")
target_link_libraries(OpenBOR-UWP PRIVATE openbor-core windowsapp windowscodecs ZLIB::ZLIB)
target_link_options(OpenBOR-UWP PRIVATE /APPCONTAINER)
set_target_properties(OpenBOR-UWP PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Release"
    VS_GLOBAL_WindowsAppContainer TRUE
    VS_GLOBAL_AppxPackage FALSE
    VS_GLOBAL_AppxPackageSigningEnabled FALSE
    VS_GLOBAL_AppxAutoIncrementPackageRevision FALSE)
