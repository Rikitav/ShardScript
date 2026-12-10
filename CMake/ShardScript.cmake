include_guard(GLOBAL)

# Prevent in-source builds so the repository root stays free of build litter.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR
        "In-source builds are disabled to keep the repository root clean. "
        "Use a CMake preset (e.g. 'cmake --preset windows-x64-clang-release' or 'cmake --preset linux-x64-release') "
        "or pass '-B out/build/<platform>/<config>'.")
endif()

# Unified output directory inside the active build tree (<build-dir>/bin).
set(SHARD_OUTPUT_DIR "${CMAKE_BINARY_DIR}/bin")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${SHARD_OUTPUT_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${SHARD_OUTPUT_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${SHARD_OUTPUT_DIR}")

foreach(_shard_cfg IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${_shard_cfg} "${SHARD_OUTPUT_DIR}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${_shard_cfg} "${SHARD_OUTPUT_DIR}")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${_shard_cfg} "${SHARD_OUTPUT_DIR}")
endforeach()
unset(_shard_cfg)

# Enforce uniform 'lib*' library naming across all platforms and compilers:
#   Windows (MSVC, clang-cl, MinGW): libShardScript.dll, lib*.dll
#   Linux   (GCC, Clang):            libShardScript.so,  lib*.so
set(CMAKE_SHARED_LIBRARY_PREFIX "lib")
set(CMAKE_SHARED_MODULE_PREFIX "lib")
set(CMAKE_IMPORT_LIBRARY_PREFIX "lib")
set(CMAKE_STATIC_LIBRARY_PREFIX "lib")

# Extracts debug symbols from a built ELF target into <target>.debug and attaches .gnu_debuglink.
function(shard_export_debug_symbols TARGET_NAME)
    if(NOT SHARD_EXPORT_DEBUG_SYMBOLS OR WIN32 OR APPLE)
        return()
    endif()
    if(NOT CMAKE_OBJCOPY)
        find_program(CMAKE_OBJCOPY objcopy)
    endif()
    if(NOT CMAKE_OBJCOPY)
        message(WARNING "SHARD_EXPORT_DEBUG_SYMBOLS is ON, but objcopy was not found; skipping for ${TARGET_NAME}")
        return()
    endif()
    add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
        COMMAND "${CMAKE_OBJCOPY}" --only-keep-debug "$<TARGET_FILE_NAME:${TARGET_NAME}>" "$<TARGET_FILE_NAME:${TARGET_NAME}>.debug"
        COMMAND "${CMAKE_OBJCOPY}" --strip-debug "$<TARGET_FILE_NAME:${TARGET_NAME}>"
        COMMAND "${CMAKE_OBJCOPY}" "--add-gnu-debuglink=$<TARGET_FILE_NAME:${TARGET_NAME}>.debug" "$<TARGET_FILE_NAME:${TARGET_NAME}>"
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:${TARGET_NAME}>"
        COMMENT "Exporting debug symbols for $<TARGET_FILE_NAME:${TARGET_NAME}>"
        VERBATIM
    )
endfunction()

# Applies standardized output directory and 'lib*' prefix properties to a shared library target.
function(shard_configure_shared_library TARGET_NAME)
    set_target_properties(${TARGET_NAME} PROPERTIES
        PREFIX "lib"
        IMPORT_PREFIX "lib"
        RUNTIME_OUTPUT_DIRECTORY "${SHARD_OUTPUT_DIR}"
        LIBRARY_OUTPUT_DIRECTORY "${SHARD_OUTPUT_DIR}"
        ARCHIVE_OUTPUT_DIRECTORY "${SHARD_OUTPUT_DIR}"
    )
    shard_export_debug_symbols(${TARGET_NAME})
endfunction()

# Applies standardized output directory properties to an executable target.
function(shard_configure_executable TARGET_NAME)
    set_target_properties(${TARGET_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${SHARD_OUTPUT_DIR}"
    )
    shard_export_debug_symbols(${TARGET_NAME})
endfunction()

# Suppresses compiler warnings on vendored third-party C/C++ source files.
function(shard_suppress_warnings)
    if(NOT ARGN)
        return()
    endif()
    if(MSVC AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        set_source_files_properties(${ARGN} PROPERTIES COMPILE_OPTIONS "/w")
    else()
        set_source_files_properties(${ARGN} PROPERTIES COMPILE_OPTIONS "-w")
    endif()
endfunction()

# Declares a ShardScript native framework shared library (lib<Name>.dll / lib<Name>.so).
function(shard_add_framework_library TARGET_NAME)
    cmake_parse_arguments(ARG "" "" "SOURCES;HEADERS;LIBRARIES;INCLUDES;SYSTEM_INCLUDES;DEFINES" ${ARGN})

    add_library(${TARGET_NAME} SHARED
        ${ARG_SOURCES}
        ${ARG_HEADERS}
    )

    shard_configure_shared_library(${TARGET_NAME})

    target_link_libraries(${TARGET_NAME} PRIVATE
        ShardScript
        ${ARG_LIBRARIES}
    )

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_include_directories(${TARGET_NAME} PUBLIC
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
        )
    endif()

    if(ARG_INCLUDES)
        target_include_directories(${TARGET_NAME} PRIVATE ${ARG_INCLUDES})
    endif()

    if(ARG_SYSTEM_INCLUDES)
        target_include_directories(${TARGET_NAME} SYSTEM PRIVATE ${ARG_SYSTEM_INCLUDES})
    endif()

    if(ARG_DEFINES)
        target_compile_definitions(${TARGET_NAME} PRIVATE ${ARG_DEFINES})
    endif()
endfunction()
