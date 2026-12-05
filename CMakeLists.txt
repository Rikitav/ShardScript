cmake_minimum_required(VERSION 3.30)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(ShardScript VERSION 0.7.0 LANGUAGES C CXX)

include(CMake/GlobalSettingsInclude.cmake OPTIONAL)

option(ENABLE_ASAN "Enable AddressSanitizer" OFF)

# Applied globally so every module is instrumented: the collector lives in the core
# library and the native libraries are where most allocations happen, so instrumenting
# only the interpreter would miss exactly the bugs the sanitizer is here for.
if(ENABLE_ASAN)
    if(MSVC)
        add_compile_options(/fsanitize=address)

        # CMake drives lld-link directly, so the compiler driver cannot add the sanitizer
        # runtime: name it here and put its directory on the link search path
        execute_process(
            COMMAND "${CMAKE_CXX_COMPILER}" -print-resource-dir
            OUTPUT_VARIABLE SHARD_ASAN_RESOURCE_DIR
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        link_directories("${SHARD_ASAN_RESOURCE_DIR}/lib/windows")
        add_link_options(
            clang_rt.asan_dynamic_runtime_thunk-x86_64.lib
            clang_rt.asan_dynamic-x86_64.lib)
    else()
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    endif()
endif()

if(MSVC)
    add_compile_options(/EHsc /W4)
    set(CMAKE_CXX_FLAGS_DEBUG "/Zi /Od")
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# --- x86-64 Release tuning -------------------------------------------------
# ThinLTO is the single largest interpreter win (cross-TU inlining of the
# bytecode dispatch helpers); AVX2 is safe on every Windows 11 x64 machine.
option(SHARD_ENABLE_AVX2 "Compile x86-64 Release builds for AVX2" ON)
option(SHARD_ENABLE_LTO "Use link-time optimization in Release builds" ON)
set(SHARD_PGO_PROFILE "" CACHE FILEPATH "LLVM profile (.profdata) used to optimize Release builds")

if(SHARD_PGO_PROFILE)
    if(NOT IS_ABSOLUTE "${SHARD_PGO_PROFILE}")
        set(SHARD_PGO_PROFILE "${CMAKE_SOURCE_DIR}/${SHARD_PGO_PROFILE}")
    endif()
    if(NOT EXISTS "${SHARD_PGO_PROFILE}")
        message(FATAL_ERROR "SHARD_PGO_PROFILE does not exist: ${SHARD_PGO_PROFILE}")
    endif()
endif()

if(MSVC)
    if(SHARD_ENABLE_AVX2)
        add_compile_options(
            "$<$<CONFIG:Release>:/arch:AVX2>"
            "$<$<CONFIG:RelWithDebInfo>:/arch:AVX2>")
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        # clang-cl: link.exe cannot consume LLVM bitcode, so ThinLTO needs lld
        if(SHARD_ENABLE_LTO)
            add_compile_options(
                "$<$<CONFIG:Release>:-flto=thin>"
                "$<$<CONFIG:RelWithDebInfo>:-flto=thin>")
            add_link_options(
                "$<$<CONFIG:Release>:-fuse-ld=lld>"
                "$<$<CONFIG:RelWithDebInfo>:-fuse-ld=lld>")
        endif()

        if(SHARD_PGO_PROFILE)
            add_compile_options(
                "$<$<CONFIG:Release>:-fprofile-use=${SHARD_PGO_PROFILE}>"
                "$<$<CONFIG:Release>:-Wno-profile-instr-unprofiled>"
                "$<$<CONFIG:Release>:-Wno-profile-instr-out-of-date>"
                # ThinLTO reports stale profile hashes through the backend
                # diagnostic group, both while compiling and at link time
                "$<$<CONFIG:Release>:-Wno-backend-plugin>")
            add_link_options(
                "$<$<CONFIG:Release>:-Wno-backend-plugin>"
                "$<$<CONFIG:RelWithDebInfo>:-Wno-backend-plugin>")
        endif()
    elseif(SHARD_ENABLE_LTO)
        add_compile_options(
            "$<$<CONFIG:Release>:/GL>"
            "$<$<CONFIG:RelWithDebInfo>:/GL>")
        add_link_options(
            "$<$<CONFIG:Release>:/LTCG>"
            "$<$<CONFIG:RelWithDebInfo>:/LTCG>")
    endif()
endif()

set(OUTPUT_DIR "${CMAKE_BINARY_DIR}/bin")

add_subdirectory(ShardScript)
add_subdirectory(ShardScript.Framework)
add_subdirectory(ShardScript.Interpreter)
