cmake_minimum_required(VERSION 3.25)
project(srf_mux VERSION 0.0.1 LANGUAGES CXX)

# A parent's SRF_BUILD_TESTS (e.g. an app that turns tests off before add_subdirectory) decides the default.
set(_srf_mux_tests_default ${PROJECT_IS_TOP_LEVEL})
if(NOT PROJECT_IS_TOP_LEVEL AND DEFINED SRF_BUILD_TESTS)
  set(_srf_mux_tests_default ${SRF_BUILD_TESTS})
endif()

# srf_engine::srf_engine comes from the parent project, or from a srf-engine checkout (default: next to this repo).
if(NOT TARGET srf_engine::srf_engine)
  set(SRF_ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../srf-engine" CACHE PATH "srf-engine checkout (fetched from GitHub when missing)")
  set(SRF_ENGINE_GIT_TAG "main" CACHE STRING "srf-engine branch or tag to fetch when there is no checkout")
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  set(SRF_BUILD_TESTS OFF)
  set(SRF_BUILD_BENCH OFF)
  if(EXISTS "${SRF_ENGINE_DIR}/CMakeLists.txt")
    add_subdirectory(${SRF_ENGINE_DIR} srf_engine_build)
  else()  # not next to this repo: fetch it once on the first configure
    include(FetchContent)
    FetchContent_Declare(srf_engine GIT_REPOSITORY https://github.com/dooboostore-robotics/srf-engine.git GIT_TAG ${SRF_ENGINE_GIT_TAG} GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(srf_engine)
  endif()
endif()

option(SRF_MUX_BUILD_TESTS "Build srf_mux tests" ${_srf_mux_tests_default})

# Command muxes: of several command topics, only the highest-priority live one goes out (twist_mux, joint_state_mux).
add_library(srf_mux STATIC
  src/nodes/joint_state_mux_node.cpp
  src/nodes/twist_mux_node.cpp
)
add_library(srf_mux::srf_mux ALIAS srf_mux)
target_include_directories(srf_mux PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(srf_mux PUBLIC srf_engine::srf_engine)
target_compile_options(srf_mux PRIVATE -Wall -Wextra -Wpedantic)

if(SRF_MUX_BUILD_TESTS)
  get_target_property(SRF_ENGINE_SOURCE_DIR srf_engine SOURCE_DIR)  # the engine's test framework (srf-engine/tests)
  enable_testing()
  add_executable(srf_mux_tests
    tests/test_mux.cpp
    ${SRF_ENGINE_SOURCE_DIR}/tests/test_main.cpp)
  target_include_directories(srf_mux_tests PRIVATE ${SRF_ENGINE_SOURCE_DIR}/tests)
  target_link_libraries(srf_mux_tests PRIVATE srf_mux::srf_mux)
  target_compile_options(srf_mux_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME srf_mux_tests COMMAND srf_mux_tests)
endif()

install(TARGETS srf_mux ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
