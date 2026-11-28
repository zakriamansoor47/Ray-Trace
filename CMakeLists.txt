
cmake_minimum_required(VERSION 3.16)
cmake_policy(SET CMP0091 NEW)

project(RayTrace LANGUAGES CXX)

# RayTrace — MetaMod:Source 2 plugin (CS2, KHook)
#
# Windows:
#   cmake -S . -B build -G "Visual Studio 17 2022" -A x64
#   cmake --build build --config Release --parallel
#
# Linux / WSL:
#   bash build_cmake.sh
#
# Windows output:
#   build/addons/RayTrace/bin/win64/RayTrace.dll
#
# Linux output:
#   build/addons/RayTrace/bin/linuxsteamrt64/RayTrace.so

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
endif()

option(RT_OPTIMIZE "Enable optimization in Release" ON)

# ---------------------------------------------------------------------------
# SDK PATH DISCOVERY
# ---------------------------------------------------------------------------

function(rt_try_path OUT_VAR)
  set(${OUT_VAR} "" PARENT_SCOPE)

  foreach(candidate IN LISTS ARGN)
    if(candidate AND EXISTS "${candidate}")
      get_filename_component(_abs "${candidate}" ABSOLUTE)
      set(${OUT_VAR} "${_abs}" PARENT_SCOPE)
      return()
    endif()
  endforeach()
endfunction()

if(NOT S2SDK_PATH AND DEFINED ENV{S2SDKCS2})
  set(S2SDK_PATH "$ENV{S2SDKCS2}")
elseif(NOT S2SDK_PATH AND DEFINED ENV{HL2SDKCS2})
  set(S2SDK_PATH "$ENV{HL2SDKCS2}")
elseif(NOT S2SDK_PATH AND HL2SDK_PATH)
  set(S2SDK_PATH "${HL2SDK_PATH}")
endif()

if(NOT MMS_PATH AND DEFINED ENV{MMSOURCE112})
  set(MMS_PATH "$ENV{MMSOURCE112}")
elseif(NOT MMS_PATH AND DEFINED ENV{MMSOURCE_DEV})
  set(MMS_PATH "$ENV{MMSOURCE_DEV}")
endif()

set(_rt_roots
  "${CMAKE_SOURCE_DIR}"
  "${CMAKE_SOURCE_DIR}/.."
  "${CMAKE_SOURCE_DIR}/../.."
)

foreach(_root IN LISTS _rt_roots)
  list(APPEND _rt_s2sdk_candidates
    "${_root}/alliedmodders/s2sdk"
    "${_root}/deps/s2sdk"
    "${_root}/s2sdk"
  )
  list(APPEND _rt_mms_candidates
    "${_root}/alliedmodders/metamod-source"
    "${_root}/deps/metamod-source"
    "${_root}/metamod-source"
  )
endforeach()

if(NOT S2SDK_PATH OR NOT EXISTS "${S2SDK_PATH}/tier0_perproject/convar.cpp")
  rt_try_path(_found_s2sdk ${_rt_s2sdk_candidates})

  if(_found_s2sdk)
    set(S2SDK_PATH "${_found_s2sdk}")
  endif()
endif()

if(NOT MMS_PATH OR NOT EXISTS "${MMS_PATH}/core/ISmmPlugin.h")
  rt_try_path(_found_mms ${_rt_mms_candidates})

  if(_found_mms)
    set(MMS_PATH "${_found_mms}")
  endif()
endif()

set(S2SDK_PATH "${S2SDK_PATH}" CACHE PATH "Path to s2sdk (cs2)")
set(MMS_PATH "${MMS_PATH}" CACHE PATH "Path to metamod-source")

if(NOT S2SDK_PATH OR NOT EXISTS "${S2SDK_PATH}/public/tier0/dbg.h")
  message(FATAL_ERROR "s2sdk not found. Set S2SDK_PATH to an alliedmodders/s2sdk (cs2) checkout.")
endif()

if(NOT EXISTS "${S2SDK_PATH}/tier0_perproject/convar.cpp")
  message(FATAL_ERROR "S2SDK_PATH (${S2SDK_PATH}) does not appear to be alliedmodders/s2sdk (missing tier0_perproject/convar.cpp).")
endif()

if(NOT MMS_PATH OR NOT EXISTS "${MMS_PATH}/core/ISmmPlugin.h")
  message(FATAL_ERROR "Metamod:Source not found. Set MMS_PATH.")
endif()

set(MMS_CORE "${MMS_PATH}/core")

# ---------------------------------------------------------------------------
# BUILD CONFIGURATION
# ---------------------------------------------------------------------------

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# VERSION
# ---------------------------------------------------------------------------

set(RT_GIT_SHA "Local")

if(DEFINED ENV{GITHUB_SHA_SHORT} AND NOT "$ENV{GITHUB_SHA_SHORT}" STREQUAL "")
  set(RT_GIT_SHA "$ENV{GITHUB_SHA_SHORT}")
else()
  find_package(Git QUIET)

  if(GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(
      COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
      WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
      OUTPUT_VARIABLE RT_GIT_SHA
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
  endif()
endif()

set(RT_SEMVER "Local")

if(DEFINED ENV{SEMVER} AND NOT "$ENV{SEMVER}" STREQUAL "")
  set(RT_SEMVER "$ENV{SEMVER}")
endif()

# ---------------------------------------------------------------------------
# COMPILE FLAGS
# ---------------------------------------------------------------------------

add_library(raytrace_flags INTERFACE)

target_compile_definitions(raytrace_flags INTERFACE
  META_IS_SOURCE2
  SOURCE_ENGINE=25
  SE_CS2=25
  GAME_DLL
  RAD_TELEMETRY_DISABLED
  PROJECT_NAMESPACE=RayTrace
  PROJECT_NAMESPACE_STR=RayTrace
  GITHUB_SHA="${RT_GIT_SHA}"
  SEMVER="${RT_SEMVER}"
)

if(WIN32)

  if(NOT MSVC)
    message(FATAL_ERROR "Windows build requires MSVC.")
  endif()

  target_compile_definitions(raytrace_flags INTERFACE
    COMPILER_MSVC
    COMPILER_MSVC64
    PLATFORM_64BITS
    X64BITS
    WIN32
    _WIN32
    _WIN64
    WINDOWS
    _WINDOWS
    NOMINMAX
    _ITERATOR_DEBUG_LEVEL=0
    _CRT_SECURE_NO_WARNINGS
    _CRT_SECURE_NO_DEPRECATE
    _CRT_NONSTDC_NO_WARNINGS
    _CRT_NONSTDC_NO_DEPRECATE
  )

  target_compile_options(raytrace_flags INTERFACE
    /W3
    /MP
    /EHsc
    /utf-8
    /Zc:__cplusplus
    /permissive-
  )

  if(CMAKE_BUILD_TYPE STREQUAL "Release" OR
     "Release" IN_LIST CMAKE_CONFIGURATION_TYPES)
    if(RT_OPTIMIZE)
      target_compile_options(raytrace_flags INTERFACE
        $<$<CONFIG:Release>:/O2>
      )
    endif()

    target_compile_definitions(raytrace_flags INTERFACE
      $<$<CONFIG:Release>:NDEBUG>
    )
  endif()

elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")

  target_compile_definitions(raytrace_flags INTERFACE
    LINUX
    _LINUX
    POSIX
    _FILE_OFFSET_BITS=64
    X64BITS
    PLATFORM_64BITS
    COMPILER_GCC
    _GLIBCXX_USE_CXX11_ABI=0
    _ITERATOR_DEBUG_LEVEL=0
    stricmp=strcasecmp
    _stricmp=strcasecmp
    _strnicmp=strncasecmp
    strnicmp=strncasecmp
    _snprintf=snprintf
    _vsnprintf=vsnprintf
    HAVE_STDINT_H
    GNUC
  )

  target_compile_options(raytrace_flags INTERFACE
    -pipe
    -fno-strict-aliasing
    -Wall
    -Wno-uninitialized
    -Wno-parentheses
    -Wno-unused
    -Wno-switch
    -Wno-sign-compare
    -Wno-attributes
    -Wno-invalid-offsetof
    -Wno-non-virtual-dtor
    -Wno-overloaded-virtual
    -Wno-conversion-null
    -Wno-write-strings
    -Wno-reorder
    -fno-threadsafe-statics
    -fvisibility=default
    -fno-omit-frame-pointer
    -fPIC
    -msse
    -mfpmath=sse
  )

  if(CMAKE_BUILD_TYPE STREQUAL "Release" AND RT_OPTIMIZE)
    target_compile_options(raytrace_flags INTERFACE -O3)
    target_compile_definitions(raytrace_flags INTERFACE NDEBUG)
  endif()

else()
  message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")
endif()

# ---------------------------------------------------------------------------
# INCLUDE DIRECTORIES
# ---------------------------------------------------------------------------

target_include_directories(raytrace_flags INTERFACE
  "${CMAKE_SOURCE_DIR}"
  "${CMAKE_SOURCE_DIR}/src"
  "${CMAKE_SOURCE_DIR}/public"
  "${CMAKE_SOURCE_DIR}/vendor"
  "${CMAKE_SOURCE_DIR}/vendor/nlohmann"
  "${CMAKE_SOURCE_DIR}/vendor/spdlog/include"
  "${MMS_CORE}"
  "${MMS_PATH}/third_party/khook/include"
  "${S2SDK_PATH}"
  "${S2SDK_PATH}/thirdparty/protobuf-3.21.8/src"
  "${S2SDK_PATH}/public"
  "${S2SDK_PATH}/public/engine2"
  "${S2SDK_PATH}/public/mathlib"
  "${S2SDK_PATH}/public/tier0"
  "${S2SDK_PATH}/public/tier1"
  "${S2SDK_PATH}/public/entity2"
  "${S2SDK_PATH}/public/game"
  "${S2SDK_PATH}/public/schemasystem"
  "${S2SDK_PATH}/game/shared"
  "${S2SDK_PATH}/common"
)

# ---------------------------------------------------------------------------
# PROTOBUF
# ---------------------------------------------------------------------------

set(RT_PROTO_FILES
  "${S2SDK_PATH}/common/valveextensions.proto"
  "${S2SDK_PATH}/common/network_connection.proto"
  "${S2SDK_PATH}/common/networkbasetypes.proto"
  "${S2SDK_PATH}/common/netmessages.proto"
  "${S2SDK_PATH}/common/engine_gcmessages.proto"
  "${S2SDK_PATH}/common/source2_steam_stats.proto"
)

if(WIN32)
  set(RT_PROTOC "${S2SDK_PATH}/devtools/bin/protoc.exe")
else()
  set(RT_PROTOC "${S2SDK_PATH}/devtools/bin/linux/protoc")
endif()

if(NOT EXISTS "${RT_PROTOC}")
  message(FATAL_ERROR "protoc not found: ${RT_PROTOC}")
endif()

set(RT_PROTO_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")

file(MAKE_DIRECTORY "${RT_PROTO_GEN_DIR}")

set(RT_PROTO_SRCS "")
set(RT_PROTO_HDRS "")

foreach(proto ${RT_PROTO_FILES})

  if(NOT EXISTS "${proto}")
    message(FATAL_ERROR "Missing proto: ${proto}")
  endif()

  get_filename_component(proto_name "${proto}" NAME_WE)

  set(out_cc "${RT_PROTO_GEN_DIR}/${proto_name}.pb.cc")
  set(out_h "${RT_PROTO_GEN_DIR}/${proto_name}.pb.h")

  list(APPEND RT_PROTO_SRCS "${out_cc}")
  list(APPEND RT_PROTO_HDRS "${out_h}")

  add_custom_command(
    OUTPUT "${out_cc}" "${out_h}"

    COMMAND "${RT_PROTOC}"
      "--cpp_out=${RT_PROTO_GEN_DIR}"
      "-I${S2SDK_PATH}/common"
      "-I${S2SDK_PATH}/thirdparty/protobuf-3.21.8/src"
      "${proto}"

    DEPENDS "${proto}"

    COMMENT "Generating ${proto_name}.pb.cc"

    VERBATIM
  )

endforeach()

add_custom_target(raytrace_protoc
  DEPENDS ${RT_PROTO_SRCS} ${RT_PROTO_HDRS}
)

# ---------------------------------------------------------------------------
# SPDLOG
# ---------------------------------------------------------------------------

set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_BENCH OFF CACHE BOOL "" FORCE)
set(SPDLOG_INSTALL OFF CACHE BOOL "" FORCE)
set(FMT_WERROR OFF CACHE BOOL "" FORCE)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(WIN32)
  add_compile_definitions(_ITERATOR_DEBUG_LEVEL=0)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_compile_definitions(_GLIBCXX_USE_CXX11_ABI=0)
endif()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/vendor/spdlog/CMakeLists.txt")
  message(FATAL_ERROR
    "vendor/spdlog missing. Run: git submodule update --init --recursive"
  )
endif()

add_subdirectory(vendor/spdlog)

set_target_properties(spdlog PROPERTIES
  POSITION_INDEPENDENT_CODE ON
)

if(WIN32)
  target_compile_definitions(spdlog PUBLIC _ITERATOR_DEBUG_LEVEL=0)
  target_compile_options(spdlog PRIVATE /utf-8)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  target_compile_definitions(spdlog PUBLIC
    _GLIBCXX_USE_CXX11_ABI=0
  )
endif()

# ---------------------------------------------------------------------------
# SOURCE FILES
# ---------------------------------------------------------------------------

set(RT_PLUGIN_SRCS
  src/plugin.cpp
  src/shared.cpp
  src/raytrace.cpp
  src/gameconfig.cpp
  src/log.cpp
  src/listeners/listeners.cpp
  src/schema/schemasystem.cpp
  vendor/dynlibutils/module.cpp
)

set(RT_SDK_SRCS
  "${S2SDK_PATH}/public/tier0/memoverride.cpp"
  "${S2SDK_PATH}/tier0_perproject/keyvalues3.cpp"
  "${S2SDK_PATH}/tier0_perproject/convar.cpp"
  "${S2SDK_PATH}/entity2/entityidentity.cpp"
  "${S2SDK_PATH}/entity2/entitysystem.cpp"
  "${S2SDK_PATH}/entity2/entitykeyvalues.cpp"
)

# ---------------------------------------------------------------------------
# SHARED LIBRARY
# ---------------------------------------------------------------------------

add_library(RayTrace SHARED
  ${RT_PLUGIN_SRCS}
  ${RT_SDK_SRCS}
  ${RT_PROTO_SRCS}
)

add_dependencies(RayTrace raytrace_protoc)

target_link_libraries(RayTrace PRIVATE
  raytrace_flags
  spdlog
)

target_include_directories(RayTrace PRIVATE
  "${RT_PROTO_GEN_DIR}"
)

set_target_properties(RayTrace PROPERTIES
  PREFIX ""
  OUTPUT_NAME "RayTrace"
)

# ---------------------------------------------------------------------------
# WINDOWS LINKING AND PACKAGING
# ---------------------------------------------------------------------------

if(WIN32)

  # Override these paths when your SDK uses a different library layout.
  set(RT_WINDOWS_LIB_DIR
    "${S2SDK_PATH}/lib/public/win64"
    CACHE PATH "s2sdk Windows x64 library directory"
  )

  set(RT_WINDOWS_LIBS
    mathlib.lib
    interfaces.lib
    tier0.lib
    steam_api64.lib
    2015/libprotobuf.lib
  )

  set(RT_SDK_LIBS "")

  foreach(lib ${RT_WINDOWS_LIBS})
    set(lib_path "${RT_WINDOWS_LIB_DIR}/${lib}")

    if(NOT EXISTS "${lib_path}")
      message(FATAL_ERROR
        "Missing Windows s2sdk library: ${lib_path}\n"
        "Set RT_WINDOWS_LIB_DIR to your actual Windows SDK library directory."
      )
    endif()

    list(APPEND RT_SDK_LIBS "${lib_path}")
  endforeach()

  target_link_libraries(RayTrace PRIVATE
    ${RT_SDK_LIBS}
    legacy_stdio_definitions
    psapi
    ws2_32
  )

  set(RT_OUT_DIR
    "${CMAKE_BINARY_DIR}/addons/RayTrace/bin/win64"
  )

  set_target_properties(RayTrace PROPERTIES
    PREFIX ""
    OUTPUT_NAME "RayTrace"
    SUFFIX ".dll"
    RUNTIME_OUTPUT_DIRECTORY "$<1:${RT_OUT_DIR}>"
    LIBRARY_OUTPUT_DIRECTORY "$<1:${RT_OUT_DIR}>"
  )

# ---------------------------------------------------------------------------
# LINUX LINKING AND PACKAGING
# ---------------------------------------------------------------------------

elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")

  set(S2SDK_LIB "${S2SDK_PATH}/lib/linux64")

  set(RT_SDK_LIBS
    "${S2SDK_LIB}/mathlib.a"
    "${S2SDK_LIB}/interfaces.a"
    "${S2SDK_LIB}/release/libprotobuf.a"
  )

  foreach(lib ${RT_SDK_LIBS})
    if(NOT EXISTS "${lib}")
      message(FATAL_ERROR "Missing s2sdk library: ${lib}")
    endif()
  endforeach()

  target_link_libraries(RayTrace PRIVATE
    ${RT_SDK_LIBS}
    dl
    pthread
    m
  )

  target_link_options(RayTrace PRIVATE
    -static-libgcc
    -static-libstdc++
    -Wl,--exclude-libs=libprotobuf.a
  )

  set(RT_OUT_DIR
    "${CMAKE_BINARY_DIR}/addons/RayTrace/bin/linuxsteamrt64"
  )

  set_target_properties(RayTrace PROPERTIES
    PREFIX ""
    OUTPUT_NAME "RayTrace"
    LIBRARY_OUTPUT_DIRECTORY "${RT_OUT_DIR}"
  )

endif()

# ---------------------------------------------------------------------------
# COMMON PACKAGING
# ---------------------------------------------------------------------------

set(RT_PKG_METAMOD "${CMAKE_BINARY_DIR}/addons/metamod")
set(RT_PKG_CFG "${CMAKE_BINARY_DIR}/addons/RayTrace")

if(WIN32)
  set(PROJECT_VDF_PLATFORM "win64")
else()
  set(PROJECT_VDF_PLATFORM "linuxsteamrt64")
endif()

configure_file(
  "${CMAKE_SOURCE_DIR}/makefiles/metamod/RayTrace.vdf.in"
  "${RT_PKG_METAMOD}/RayTrace.vdf"
)

add_custom_target(raytrace_package ALL
  DEPENDS RayTrace

  COMMAND ${CMAKE_COMMAND} -E make_directory
    "${RT_PKG_METAMOD}"

  COMMAND ${CMAKE_COMMAND} -E make_directory
    "${RT_PKG_CFG}"

  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_SOURCE_DIR}/configs/addons/RayTrace/gamedata.json"
    "${RT_PKG_CFG}/"

  COMMENT "Packaging RayTrace plugin"
)

# ---------------------------------------------------------------------------
# SUMMARY
# ---------------------------------------------------------------------------

message(STATUS "----------------------------------------")
message(STATUS "RayTrace Configuration")
message(STATUS "----------------------------------------")
message(STATUS "Platform: ${CMAKE_SYSTEM_NAME}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "s2sdk:    ${S2SDK_PATH}")
message(STATUS "Metamod:  ${MMS_PATH}")
message(STATUS "SEMVER:   ${RT_SEMVER}")
message(STATUS "Git SHA:  ${RT_GIT_SHA}")

if(WIN32)
  message(STATUS "Output:   ${RT_OUT_DIR}/RayTrace.dll")
else()
  message(STATUS "Output:   ${RT_OUT_DIR}/RayTrace.so")
endif()

message(STATUS "----------------------------------------")
