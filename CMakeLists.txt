cmake_minimum_required(VERSION 3.25)

project(ShardScript VERSION 0.7.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include("${CMAKE_CURRENT_SOURCE_DIR}/CMake/ShardScript.cmake")

# --- Build options ----------------------------------------------------------
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(SHARD_ENABLE_AVX2 "Compile x86-64 Release builds for AVX2" ON)
option(SHARD_ENABLE_LTO "Use link-time optimization in Release builds" ON)
set(SHARD_PGO_PROFILE "" CACHE FILEPATH "LLVM profile (.profdata) used to optimize Release builds")

# --- Sanitizers -------------------------------------------------------------
# Applied globally so every module is instrumented: the collector lives in the core
# library and the native libraries are where most allocations happen, so instrumenting
# only the interpreter would miss exactly the bugs the sanitizer is here for.
if(ENABLE_ASAN)
    if(MSVC)
        add_compile_options(/fsanitize=address)

        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            # CMake drives lld-link directly, so the compiler driver cannot add the sanitizer
            # runtime: name it here and put its directory on the link search path.
            execute_process(
                COMMAND "${CMAKE_CXX_COMPILER}" -print-resource-dir
                OUTPUT_VARIABLE SHARD_ASAN_RESOURCE_DIR
                OUTPUT_STRIP_TRAILING_WHITESPACE)
            link_directories("${SHARD_ASAN_RESOURCE_DIR}/lib/windows")
            add_link_options(
                clang_rt.asan_dynamic_runtime_thunk-x86_64.lib
                clang_rt.asan_dynamic-x86_64.lib)
        endif()
    else()
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
endif()

# --- Diagnostics & baseline flags -------------------------------------------
if(MSVC)
    add_compile_options(/EHsc /W4)
    set(CMAKE_CXX_FLAGS_DEBUG "/Zi /Od")
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# --- Release tuning (AVX2, LTO, PGO) ----------------------------------------
if(SHARD_PGO_PROFILE)
    if(NOT IS_ABSOLUTE "${SHARD_PGO_PROFILE}")
        set(SHARD_PGO_PROFILE "${CMAKE_SOURCE_DIR}/${SHARD_PGO_PROFILE}")
    endif()
    if(NOT EXISTS "${SHARD_PGO_PROFILE}")
        message(FATAL_ERROR "SHARD_PGO_PROFILE does not exist: ${SHARD_PGO_PROFILE}")
    endif()
endif()

if(SHARD_ENABLE_AVX2 AND (CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|x64)$" OR CMAKE_VS_PLATFORM_NAME STREQUAL "x64"))
    if(MSVC)
        add_compile_options(
            "$<$<CONFIG:Release>:/arch:AVX2>"
            "$<$<CONFIG:RelWithDebInfo>:/arch:AVX2>")
    else()
        add_compile_options(
            "$<$<CONFIG:Release>:-mavx2>"
            "$<$<CONFIG:RelWithDebInfo>:-mavx2>")
    endif()
endif()

if(SHARD_ENABLE_LTO)
    if(MSVC)
        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            # clang-cl: link.exe cannot consume LLVM bitcode, so ThinLTO needs lld.
            add_compile_options(
                "$<$<CONFIG:Release>:-flto=thin>"
                "$<$<CONFIG:RelWithDebInfo>:-flto=thin>")
            add_link_options(
                "$<$<CONFIG:Release>:-fuse-ld=lld>"
                "$<$<CONFIG:RelWithDebInfo>:-fuse-ld=lld>")
        else()
            add_compile_options(
                "$<$<CONFIG:Release>:/GL>"
                "$<$<CONFIG:RelWithDebInfo>:/GL>")
            add_link_options(
                "$<$<CONFIG:Release>:/LTCG>"
                "$<$<CONFIG:RelWithDebInfo>:/LTCG>")
        endif()
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(
            "$<$<CONFIG:Release>:-flto=thin>"
            "$<$<CONFIG:RelWithDebInfo>:-flto=thin>")
        add_link_options(
            "$<$<CONFIG:Release>:-flto=thin>"
            "$<$<CONFIG:RelWithDebInfo>:-flto=thin>")
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        add_compile_options(
            "$<$<CONFIG:Release>:-flto=auto>"
            "$<$<CONFIG:RelWithDebInfo>:-flto=auto>")
        add_link_options(
            "$<$<CONFIG:Release>:-flto=auto>"
            "$<$<CONFIG:RelWithDebInfo>:-flto=auto>")
    endif()
endif()

if(SHARD_PGO_PROFILE AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(
        "$<$<CONFIG:Release>:-fprofile-use=${SHARD_PGO_PROFILE}>"
        "$<$<CONFIG:Release>:-Wno-profile-instr-unprofiled>"
        "$<$<CONFIG:Release>:-Wno-profile-instr-out-of-date>"
        # ThinLTO reports stale profile hashes through the backend
        # diagnostic group, both while compiling and at link time.
        "$<$<CONFIG:Release>:-Wno-backend-plugin>")
    add_link_options(
        "$<$<CONFIG:Release>:-Wno-backend-plugin>"
        "$<$<CONFIG:RelWithDebInfo>:-Wno-backend-plugin>")
endif()

# --- Targets ----------------------------------------------------------------
add_subdirectory(ShardScript)
add_subdirectory(ShardScript.Framework)
add_subdirectory(ShardScript.Interpreter)
