include("cmake/libuv.cmake")
include("cmake/mimalloc.cmake")
include("cmake/string-intern.cmake")

file(GLOB_RECURSE SHARDSCRIPT_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB_RECURSE SHARDSCRIPT_HEADERS CONFIGURE_DEPENDS "include/*.hpp")

add_library(ShardScript SHARED
    ${SHARDSCRIPT_SOURCES}
    ${SHARDSCRIPT_HEADERS}
    ${LIBUV_SOURCES}
    ${MIMALLOC_SOURCES}
    ${STRING_INTERN_SOURCES}
)
add_library(ShardScript::ShardScript ALIAS ShardScript)

shard_configure_shared_library(ShardScript)

shard_suppress_warnings(
    ${LIBUV_SOURCES}
    ${MIMALLOC_SOURCES}
    ${STRING_INTERN_SOURCES}
)

target_compile_definitions(ShardScript PRIVATE
    ${LIBUV_DEFINES}
    ${MIMALLOC_DEFINES}
    "SHARD_API_EXPORT"
    "UNICODE"
    "_UNICODE"
    "_CRT_SECURE_NO_WARNINGS"
)

if(WIN32)
    target_compile_definitions(ShardScript PRIVATE
        "WIN32_LEAN_AND_MEAN"
        "NOMINMAX"
        "NOGDI"
    )
endif()

if(ENABLE_ASAN)
    target_compile_definitions(ShardScript PRIVATE
        "MI_TRACK=ASAN"
    )
endif()

target_include_directories(ShardScript PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/third-party"
    "${CMAKE_CURRENT_SOURCE_DIR}/third-party/string-intern/include"
)

target_include_directories(ShardScript SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/third-party/mimalloc/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/third-party/libuv/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/third-party/libuv/src"
)

target_link_libraries(ShardScript PRIVATE
    ${LIBUV_LIBRARIES}
    ${CMAKE_DL_LIBS}
)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(ShardScript PRIVATE
        $<$<COMPILE_LANGUAGE:C>:-Wno-incompatible-pointer-types>)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(ShardScript PRIVATE
        $<$<COMPILE_LANGUAGE:C>:-Wno-incompatible-pointer-types -Wno-discarded-qualifiers>)
endif()
