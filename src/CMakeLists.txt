# One static library for each layer of cmake/GripTruckLayers.cmake: griptruck_base, griptruck_values, and so on.
# `GripTruck::<layer>` brings the layers below it along. A product links a store by name, so no other layer
# depends on the stores.
include(GripTruckLayers)

if(APPLE)
  set(_griptruck_platform mac)
elseif(WIN32)
  set(_griptruck_platform win)
else()
  set(_griptruck_platform linux)
endif()

set(_griptruck_sources "")
set(_griptruck_below "")
foreach(_layer IN LISTS GRIPTRUCK_LAYER_ORDER)
  set(_files "")
  foreach(_unit IN LISTS GRIPTRUCK_LAYER_${_layer})
    if(_unit MATCHES "^(mac|win|linux)/" AND NOT CMAKE_MATCH_1 STREQUAL _griptruck_platform)
      continue()
    endif()
    foreach(_suffix IN ITEMS cpp mm)
      if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_unit}.${_suffix}" AND (APPLE OR NOT _suffix STREQUAL "mm"))
        list(APPEND _files "${_unit}.${_suffix}")
      endif()
    endforeach()
  endforeach()
  if(NOT _files)
    continue()
  endif()
  add_library(griptruck_${_layer} STATIC ${_files})
  add_library(GripTruck::${_layer} ALIAS griptruck_${_layer})
  target_include_directories(griptruck_${_layer}
    PUBLIC "${PROJECT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
  target_compile_features(griptruck_${_layer} PUBLIC cxx_std_20)
  target_link_libraries(griptruck_${_layer}
    PUBLIC ${_griptruck_below}
    PRIVATE $<BUILD_INTERFACE:griptruck_options>)
  set(_griptruck_below griptruck_${_layer})
  list(APPEND _griptruck_sources ${_files})
endforeach()

target_compile_definitions(griptruck_base PRIVATE GRIPTRUCK_VERSION_TEXT="${PROJECT_VERSION}")

# The check runs in every build, before the first library, when a source or a list has changed.
file(GLOB_RECURSE _griptruck_checked CONFIGURE_DEPENDS
  "${PROJECT_SOURCE_DIR}/include/*.h*" "${CMAKE_CURRENT_SOURCE_DIR}/*.h*" "${CMAKE_CURRENT_SOURCE_DIR}/*.c*" "${CMAKE_CURRENT_SOURCE_DIR}/*.m*")
set(_stamp "${CMAKE_CURRENT_BINARY_DIR}/layers.stamp")
add_custom_command(OUTPUT "${_stamp}"
  COMMAND "${CMAKE_COMMAND}" "-DGRIPTRUCK_ROOT=${PROJECT_SOURCE_DIR}" "-DGRIPTRUCK_STAMP=${_stamp}"
    -P "${PROJECT_SOURCE_DIR}/cmake/GripTruckCheckLayers.cmake"
  DEPENDS ${_griptruck_checked}
    "${PROJECT_SOURCE_DIR}/cmake/GripTruckLayers.cmake" "${PROJECT_SOURCE_DIR}/cmake/GripTruckCheckLayers.cmake"
  COMMENT "Checking the layers"
  VERBATIM)
add_custom_target(griptruck_layers DEPENDS "${_stamp}")
add_dependencies(griptruck_base griptruck_layers)
