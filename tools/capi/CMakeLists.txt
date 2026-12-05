cmake_minimum_required(VERSION 3.16)
project(capigen CXX)

# ---------------------------------------------------------------------------
# capigen - the ShardScript C API generator, built on Clang libTooling.
#
# It needs an LLVM/Clang *development* install (headers plus the static Clang
# libraries), not just libclang.dll. The one known-good prefix on this machine
# is the environment the Capiparity tool was built against:
#
#   cmake -B build -G Ninja \
#     -DCMAKE_MAKE_PROGRAM="D:/repos/Rikitav/Capiparity/capiparity-env/Library/bin/ninja.exe" \
#     -DCMAKE_PREFIX_PATH="D:/repos/Rikitav/Capiparity/capiparity-env/Library" \
#     -DCMAKE_BUILD_TYPE=Release
#   cmake --build build
#
# Run from a Visual Studio developer environment (vcvars64.bat). The tool is not
# part of the ShardScript build; it is a host-side generator, and the generated
# files are what the project compiles.
# ---------------------------------------------------------------------------

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Clang REQUIRED CONFIG)
find_package(LLVM REQUIRED CONFIG)

message(STATUS "capigen: LLVM ${LLVM_PACKAGE_VERSION} from ${LLVM_DIR}")

add_executable(capigen main.cpp)

target_include_directories(capigen SYSTEM PRIVATE
  ${CLANG_INCLUDE_DIRS}
  ${LLVM_INCLUDE_DIRS}
)

separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND "${LLVM_DEFINITIONS}")
target_compile_definitions(capigen PRIVATE ${LLVM_DEFINITIONS_LIST})

if(NOT LLVM_ENABLE_RTTI)
  if(MSVC)
    target_compile_options(capigen PRIVATE /GR-)
  else()
    target_compile_options(capigen PRIVATE -fno-rtti)
  endif()
endif()

target_link_libraries(capigen PRIVATE
  clangTooling
  clangFrontend
  clangParse
  clangSema
  clangAnalysis
  clangEdit
  clangAST
  clangLex
  clangBasic
  clangDriver
  clangSerialization
  clangToolingCore
  clangSupport
)

llvm_map_components_to_libnames(LLVM_LIBS
  support
  core
  option
)
target_link_libraries(capigen PRIVATE ${LLVM_LIBS})

if(MSVC)
  target_compile_definitions(capigen PRIVATE
    _CRT_SECURE_NO_WARNINGS
    _CRT_NON_CONFORMING_SWPRINTFS
  )
endif()