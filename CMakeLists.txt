cmake_minimum_required(VERSION 3.16)
option(DIGITIZER_API_EXAMPLES_BUILD_LABVIEW "Prepare the standalone LabVIEW example component" OFF)
if(DIGITIZER_API_EXAMPLES_BUILD_LABVIEW)
    project(digitizer-api-example VERSION 1.0.0 LANGUAGES NONE)
    add_subdirectory(labview)
    return()
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ccache.cmake")
if(CMAKE_HOST_WIN32 AND DIGITIZER_API_CCACHE_EXECUTABLE AND POLICY CMP0141)
    # Select the debug format before the first project() enables MSVC.
    cmake_policy(SET CMP0141 NEW)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
endif()
project(digitizer-api-example VERSION 1.0.0)

if(CMAKE_HOST_WIN32 AND MSVC AND DIGITIZER_API_CCACHE_EXECUTABLE)
    # Also handle old CMake caches and parents using the legacy debug flags.
    # ccache cannot cache the shared compiler PDB produced by /Zi or /ZI.
    foreach(_digitizer_examples_lang IN ITEMS C CXX)
        foreach(_digitizer_examples_config IN ITEMS DEBUG RELWITHDEBINFO)
            set(_digitizer_examples_flags "CMAKE_${_digitizer_examples_lang}_FLAGS_${_digitizer_examples_config}")
            string(REGEX REPLACE "(^|[ \t])[-/]Z[iI]([ \t]|$)" "\\1/Z7\\2"
                ${_digitizer_examples_flags} "${${_digitizer_examples_flags}}")
        endforeach()
    endforeach()
    unset(_digitizer_examples_flags)
    unset(_digitizer_examples_config)
    unset(_digitizer_examples_lang)
endif()

include(FetchContent)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(FETCHCONTENT_QUIET OFF)

set(DIGITIZER_API_EXAMPLES_PREBUILD_LIBS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs"
    CACHE PATH "Root directory of prebuilt third-party libraries")

if(WIN32)
    set(_DIGITIZER_API_EXAMPLES_DEFAULT_API_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/digitizer-api/win64")
elseif(LINUX)
    set(_DIGITIZER_API_EXAMPLES_DEFAULT_API_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/digitizer-api/linux")
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

set(DIGITIZER_API_EXAMPLES_API_ROOT "${_DIGITIZER_API_EXAMPLES_DEFAULT_API_ROOT}"
    CACHE PATH "Root directory of the prebuilt Digitizer API")

option(DIGITIZER_API_EXAMPLES_ENABLE_HARDWARE_TESTS
       "Build tests that require a connected digitizer device"
       OFF)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(_DIGITIZER_API_EXAMPLES_LIBS_VARIANT "debug")
else()
    set(_DIGITIZER_API_EXAMPLES_LIBS_VARIANT "release")
endif()

set(absl_DIR "${DIGITIZER_API_EXAMPLES_PREBUILD_LIBS_ROOT}/grpc/${_DIGITIZER_API_EXAMPLES_LIBS_VARIANT}/lib/cmake/absl")
set(utf8_range_DIR "${DIGITIZER_API_EXAMPLES_PREBUILD_LIBS_ROOT}/grpc/${_DIGITIZER_API_EXAMPLES_LIBS_VARIANT}/lib/cmake/utf8_range")
set(protobuf_DIR "${DIGITIZER_API_EXAMPLES_PREBUILD_LIBS_ROOT}/grpc/${_DIGITIZER_API_EXAMPLES_LIBS_VARIANT}/lib/cmake/protobuf")
set(gRPC_DIR "${DIGITIZER_API_EXAMPLES_PREBUILD_LIBS_ROOT}/grpc/${_DIGITIZER_API_EXAMPLES_LIBS_VARIANT}/lib/cmake/grpc")

if(NOT TARGET valijson)
    add_library(valijson INTERFACE)
    target_compile_definitions(valijson INTERFACE VALIJSON_USE_EXCEPTIONS=1)
    if(WIN32)
        target_include_directories(valijson INTERFACE
            "${DIGITIZER_API_EXAMPLES_API_ROOT}/${CMAKE_BUILD_TYPE}/include/valijson")
    else()
        target_include_directories(valijson INTERFACE
            "${DIGITIZER_API_EXAMPLES_API_ROOT}/${CMAKE_BUILD_TYPE}/include/valijson")
    endif()
endif()

if(WIN32)

set(digiscope-api_DIR "${DIGITIZER_API_EXAMPLES_API_ROOT}/${CMAKE_BUILD_TYPE}/lib/cmake/")

find_package(absl CONFIG REQUIRED)
find_package(utf8_range CONFIG REQUIRED)
find_package(protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

find_package(digiscope-api)

elseif(LINUX)

set(digiscope-api_DIR "${DIGITIZER_API_EXAMPLES_API_ROOT}/${CMAKE_BUILD_TYPE}/share/")

find_package(absl CONFIG REQUIRED)
find_package(utf8_range CONFIG REQUIRED)
find_package(protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

find_package(digiscope-api)

endif()

find_package(Qt6 REQUIRED COMPONENTS Core Network StateMachine)

enable_testing()

add_subdirectory(src)
add_subdirectory(tests)
