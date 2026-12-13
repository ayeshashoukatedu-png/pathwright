cmake_minimum_required(VERSION 3.21)
project(PathfindingVisualizer LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(PATHCORE_BUILD_TESTS "Build the GoogleTest suite" ON)
option(PATHCORE_BUILD_TOOLS "Build the native benchmark CLI" ON)
option(PATHCORE_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if(PATHCORE_SANITIZE AND NOT EMSCRIPTEN)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

add_library(pathcore STATIC
  cpp/src/Types.cpp
  cpp/src/Grid.cpp
  cpp/src/GridGraph.cpp
  cpp/src/Algorithm.cpp
  cpp/src/Dijkstra.cpp
  cpp/src/AStar.cpp
  cpp/src/BFS.cpp
  cpp/src/DFS.cpp
  cpp/src/MazeGenerator.cpp
  cpp/src/Benchmark.cpp)
target_include_directories(pathcore PUBLIC cpp/include)
target_compile_options(pathcore PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic -Wconversion -Wshadow>)

if(EMSCRIPTEN)
  add_executable(pathcore_wasm cpp/bindings/WasmBindings.cpp)
  target_link_libraries(pathcore_wasm PRIVATE pathcore)
  set_target_properties(pathcore_wasm PROPERTIES OUTPUT_NAME pathcore SUFFIX ".js"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/web/engine)
  target_link_options(pathcore_wasm PRIVATE
    -lembind
    -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createPathCore
    -sENVIRONMENT=worker,node
    -sALLOW_MEMORY_GROWTH=1 -sFILESYSTEM=0)
elseif(PATHCORE_BUILD_TOOLS)
  add_executable(pathcore_bench cpp/tools/bench_cli.cpp)
  target_link_libraries(pathcore_bench PRIVATE pathcore)
endif()

if(PATHCORE_BUILD_TESTS)
  include(FetchContent)
  FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  if(EMSCRIPTEN)
    set(gtest_disable_pthreads ON CACHE BOOL "" FORCE)
  endif()
  FetchContent_MakeAvailable(googletest)

  enable_testing()
  add_executable(pathcore_tests
    tests/test_grid.cpp
    tests/test_grid_graph.cpp
    tests/test_heuristics.cpp
    tests/test_dijkstra.cpp
    tests/test_astar.cpp
    tests/test_bfs.cpp
    tests/test_dfs.cpp
    tests/test_common_scenarios.cpp
    tests/test_differential.cpp
    tests/test_maze.cpp
    tests/test_benchmark.cpp)
  target_include_directories(pathcore_tests PRIVATE tests)
  target_link_libraries(pathcore_tests PRIVATE pathcore GTest::gtest_main)
  if(EMSCRIPTEN)
    target_link_options(pathcore_tests PRIVATE -sENVIRONMENT=node -sALLOW_MEMORY_GROWTH=1)
  endif()
  include(GoogleTest)
  gtest_discover_tests(pathcore_tests DISCOVERY_MODE PRE_TEST)
endif()
