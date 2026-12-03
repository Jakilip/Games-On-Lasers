cmake_minimum_required(VERSION 4.2)
project(GOL)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(GOL_BUILD_SHARED "Build GOL as a shared library (DLL)" ON)

find_package(SDL3 REQUIRED CONFIG)

file(GLOB_RECURSE GOL_SOURCES CONFIGURE_DEPENDS
        GOL/DACs/*.cpp
        GOL/Utilities/*.cpp
        GOL/Rendering/*.cpp
        GOL/Input/*.cpp)

# plt-windows / plt-posix are mutually exclusive platform backends
list(FILTER GOL_SOURCES EXCLUDE REGEX "plt-(windows|posix)\\.cpp$")

if(WIN32)
    list(APPEND GOL_SOURCES GOL/DACs/HeliosDAC/idn/plt-windows.cpp)
else()
    list(APPEND GOL_SOURCES GOL/DACs/HeliosDAC/idn/plt-posix.cpp)
endif()

if(GOL_BUILD_SHARED)
    add_library(GOL SHARED ${GOL_SOURCES})
else()
    add_library(GOL STATIC ${GOL_SOURCES})
endif()

# Generates ${CMAKE_CURRENT_BINARY_DIR}/gol_export.h with GOL_EXPORT
include(GenerateExportHeader)
generate_export_header(GOL EXPORT_FILE_NAME gol_export.h)

# Quick route: export everything on Windows. Remove once you've annotated
# your public classes/functions with GOL_EXPORT.
set_target_properties(GOL PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS ON
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON)

target_include_directories(GOL PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>)

# libusb
target_link_libraries(GOL PRIVATE usb-1.0)

# Windows system libs
if(WIN32)
    target_link_libraries(GOL PRIVATE usb-1.0 ws2_32 winmm iphlpapi)
endif()

# SDL3
target_link_libraries(GOL PRIVATE SDL3::SDL3)

add_executable(GOLTest testing.cpp)
target_link_libraries(GOLTest PRIVATE GOL)

# Copy GOL.dll, libusb-1.0.dll and SDL3.dll next to the exe on Windows
if(WIN32)
    add_custom_command(TARGET GOLTest POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy -t $<TARGET_FILE_DIR:GOLTest>
            $<TARGET_RUNTIME_DLLS:GOLTest>
            COMMAND_EXPAND_LISTS)
endif()