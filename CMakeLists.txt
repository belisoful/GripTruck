cmake_minimum_required(VERSION 3.24)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/version.txt" GRIPTRUCK_VERSION_TEXT)
string(STRIP "${GRIPTRUCK_VERSION_TEXT}" GRIPTRUCK_VERSION_TEXT)

project(GripTruck
  VERSION ${GRIPTRUCK_VERSION_TEXT}
  DESCRIPTION "The common tools of the Grip plug-in libraries, without any plug-in host"
  LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJCXX)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

option(GRIPTRUCK_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(GRIPTRUCK_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(GRIPTRUCK_COVERAGE "Instrument for source-based coverage (clang)" OFF)
set(GRIPTRUCK_SANITIZER "" CACHE STRING "Sanitizers to enable: address, thread, undefined (semicolon separated)")
set(GRIPTRUCK_COVERAGE_MIN "85" CACHE STRING "Minimum line coverage percentage the coverage script enforces")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "13.5" CACHE STRING "Minimum macOS version" FORCE)
endif()

include(GripTruckCompiler)

add_subdirectory(src)

if(GRIPTRUCK_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
