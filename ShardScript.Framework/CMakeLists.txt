option(SHARD_BUILD_MATHLIB "Build Mathlib framework library" ON)
option(SHARD_BUILD_COLLECTIONS "Build Collections framework library" ON)
option(SHARD_BUILD_LINQ "Build Linq framework library" ON)
option(SHARD_BUILD_STREAMS "Build Streams framework library" ON)
option(SHARD_BUILD_FILESYSTEM "Build FileSystem framework library" ON)
option(SHARD_BUILD_SOCKETS "Build Sockets framework library" OFF)
option(SHARD_BUILD_HTTPLIB "Build HttpLib framework library" OFF)

if(SHARD_BUILD_MATHLIB)
    add_subdirectory(Mathlib)
endif()

if(SHARD_BUILD_COLLECTIONS)
    add_subdirectory(Collections)
endif()

if(SHARD_BUILD_LINQ)
    add_subdirectory(Linq)
endif()

if(SHARD_BUILD_STREAMS)
    add_subdirectory(Streams)
endif()

if(SHARD_BUILD_FILESYSTEM)
    add_subdirectory(FileSystem)
endif()

if(SHARD_BUILD_SOCKETS)
    add_subdirectory(Sockets)
endif()

if(SHARD_BUILD_HTTPLIB)
    add_subdirectory(HttpLib)
endif()
