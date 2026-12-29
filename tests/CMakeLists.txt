include(FetchContent)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
  URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(INSTALL_GTEST OFF CACHE INTERNAL "")
set(BUILD_GMOCK OFF CACHE INTERNAL "")
set(gtest_force_shared_crt ON CACHE INTERNAL "")
FetchContent_MakeAvailable(googletest)
include(GoogleTest)

# A test file that this list lacks would never run, and nothing else would tell.
file(READ CMakeLists.txt GRIPTRUCK_TEST_LIST)
file(GLOB_RECURSE GRIPTRUCK_TEST_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS *Tests.cpp *Tests.mm *Tests.py)
foreach(test_file IN LISTS GRIPTRUCK_TEST_FILES)
  string(FIND "${GRIPTRUCK_TEST_LIST}" "${test_file}" found)
  if(found EQUAL -1)
    message(FATAL_ERROR "tests/CMakeLists.txt does not list tests/${test_file}, so its tests would never run")
  endif()
endforeach()

add_executable(griptruck_core_tests
  core/VersionTests.cpp
)
target_link_libraries(griptruck_core_tests PRIVATE GripTruck::base griptruck_options GTest::gtest_main)
target_compile_definitions(griptruck_core_tests PRIVATE GRIPTRUCK_EXPECTED_VERSION="${GRIPTRUCK_VERSION_TEXT}")
gtest_discover_tests(griptruck_core_tests DISCOVERY_MODE PRE_TEST)

# The scripts and the stored files are checked with Python.
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
foreach(script IN ITEMS
    scripts/LayerCheckTests.py
    formats/FormatFilesTests.py
    formats/KernelModuleTests.py)
  get_filename_component(name "${script}" NAME_WE)
  add_test(NAME ${name} COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/${script}")
  set_tests_properties(${name} PROPERTIES ENVIRONMENT "GRIPTRUCK_CMAKE=${CMAKE_COMMAND}")
endforeach()
