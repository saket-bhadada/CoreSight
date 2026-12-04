cmake_minimum_required(VERSION 3.24)
project(astra_engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(ASTRA_SANITIZE "Build with ASan + UBSan" OFF)
if(ASTRA_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

include(FetchContent)

FetchContent_Declare(ts_core   GIT_REPOSITORY https://github.com/tree-sitter/tree-sitter.git
                               GIT_TAG v0.22.6 GIT_SHALLOW TRUE SOURCE_SUBDIR _none)
FetchContent_Declare(ts_python GIT_REPOSITORY https://github.com/tree-sitter/tree-sitter-python.git
                               GIT_TAG v0.21.0 GIT_SHALLOW TRUE SOURCE_SUBDIR _none)
FetchContent_Declare(ts_cpp    GIT_REPOSITORY https://github.com/tree-sitter/tree-sitter-cpp.git
                               GIT_TAG v0.22.3 GIT_SHALLOW TRUE SOURCE_SUBDIR _none)
FetchContent_MakeAvailable(ts_core ts_python ts_cpp)

add_library(tree_sitter_core STATIC ${ts_core_SOURCE_DIR}/lib/src/lib.c)
target_include_directories(tree_sitter_core
  PUBLIC  ${ts_core_SOURCE_DIR}/lib/include
  PRIVATE ${ts_core_SOURCE_DIR}/lib/src)

add_library(ts_grammar_python STATIC
  ${ts_python_SOURCE_DIR}/src/parser.c ${ts_python_SOURCE_DIR}/src/scanner.c)
target_include_directories(ts_grammar_python PRIVATE ${ts_python_SOURCE_DIR}/src)

add_library(ts_grammar_cpp STATIC
  ${ts_cpp_SOURCE_DIR}/src/parser.c ${ts_cpp_SOURCE_DIR}/src/scanner.c)
target_include_directories(ts_grammar_cpp PRIVATE ${ts_cpp_SOURCE_DIR}/src)

add_library(astra_core STATIC
  src/string_pool.cpp src/graph.cpp src/indexer.cpp src/traversal.cpp)
target_include_directories(astra_core PUBLIC include)
target_link_libraries(astra_core PRIVATE tree_sitter_core ts_grammar_python ts_grammar_cpp)
target_compile_options(astra_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(astra_cli src/main.cpp)
target_link_libraries(astra_cli PRIVATE astra_core)
target_compile_options(astra_cli PRIVATE -Wall -Wextra -Wpedantic)