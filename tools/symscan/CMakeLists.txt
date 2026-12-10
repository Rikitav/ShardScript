cmake_minimum_required(VERSION 3.16)
project(symscan CXX)

# ---------------------------------------------------------------------------
# symscan - ShardScript SymbolBuilder AST scanner, built on Clang libTooling.
#
# Scans C++ library source files for shard::SymbolBuilder DSL chains
# (including branching chains, inline/template helpers, and cross-TU slot
# bindings) and emits the discovered ShardScript symbol definitions as JSON.
#
# Configure and build with build.bat (or from vcvars64.bat):
#   cmake -B build -G Ninja ^
#     -DCMAKE_MAKE_PROGRAM="D:/repos/Rikitav/Capiparity/capiparity-env/Library/bin/ninja.exe" ^
#     -DCMAKE_PREFIX_PATH="D:/repos/Rikitav/Capiparity/capiparity-env/Library" ^
#     -DCMAKE_BUILD_TYPE=Release
#   cmake --build build
# ---------------------------------------------------------------------------

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Clang REQUIRED CONFIG)
find_package(LLVM REQUIRED CONFIG)

message(STATUS "symscan: LLVM ${LLVM_PACKAGE_VERSION} from ${LLVM_DIR}")

add_executable(symscan
  main.cpp
  SymbolModel.cpp
  AstScanner.cpp
)

target_include_directories(symscan PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

target_include_directories(symscan SYSTEM PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/third-party/nlohmann-json/include
  ${CLANG_INCLUDE_DIRS}
  ${LLVM_INCLUDE_DIRS}
)

separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND "${LLVM_DEFINITIONS}")
target_compile_definitions(symscan PRIVATE ${LLVM_DEFINITIONS_LIST})

if(NOT LLVM_ENABLE_RTTI)
  if(MSVC)
    target_compile_options(symscan PRIVATE /GR-)
  else()
    target_compile_options(symscan PRIVATE -fno-rtti)
  endif()
endif()

target_link_libraries(symscan PRIVATE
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
target_link_libraries(symscan PRIVATE ${LLVM_LIBS})

if(MSVC)
  target_compile_definitions(symscan PRIVATE
    _CRT_SECURE_NO_WARNINGS
    _CRT_NON_CONFORMING_SWPRINTFS
  )
endif()
