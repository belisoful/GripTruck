# Fails when a file breaks the layers of GripTruckLayers.cmake.
#
#   cmake -DGRIPTRUCK_ROOT=<repository> [-DGRIPTRUCK_STAMP=<file>] -P cmake/GripTruckCheckLayers.cmake
#
# - Every file belongs to one layer, and a layer includes only itself and the layers below it.
# - A header from outside is on the list of GripTruckLayers.cmake, so a host SDK cannot come in.
# - No text in the code names a plug-in host. The caller states a capability instead.
cmake_minimum_required(VERSION 3.24)

if(NOT GRIPTRUCK_ROOT)
  message(FATAL_ERROR "GRIPTRUCK_ROOT names no repository")
endif()
include("${GRIPTRUCK_ROOT}/cmake/GripTruckLayers.cmake")

set(_host_names "com\\.apple\\.(FinalCut|motionapp)|com\\.blackmagic-?design|com\\.adobe\\.|DaVinci|Final Cut|After Effects|Premiere|Natron|Nuke")

# A file's unit, or empty for a file outside the two source roots.
function(_griptruck_unit _path _out)
  set(_unit "")
  if(_path MATCHES "^(include/griptruck|src)/(.+)$")
    string(REGEX REPLACE "\\.[A-Za-z]+$" "" _unit "${CMAKE_MATCH_2}")
  endif()
  set(${_out} "${_unit}" PARENT_SCOPE)
endfunction()

# The place of a unit's layer in the order, or -1.
function(_griptruck_rank _unit _out)
  set(_rank -1)
  set(_place 0)
  foreach(_layer IN LISTS GRIPTRUCK_LAYER_ORDER)
    if(_unit IN_LIST GRIPTRUCK_LAYER_${_layer})
      set(_rank ${_place})
      break()
    endif()
    math(EXPR _place "${_place} + 1")
  endforeach()
  set(${_out} ${_rank} PARENT_SCOPE)
endfunction()

file(GLOB_RECURSE _files RELATIVE "${GRIPTRUCK_ROOT}"
  "${GRIPTRUCK_ROOT}/include/*.h" "${GRIPTRUCK_ROOT}/include/*.hpp"
  "${GRIPTRUCK_ROOT}/src/*.h" "${GRIPTRUCK_ROOT}/src/*.hpp" "${GRIPTRUCK_ROOT}/src/*.c" "${GRIPTRUCK_ROOT}/src/*.cpp"
  "${GRIPTRUCK_ROOT}/src/*.m" "${GRIPTRUCK_ROOT}/src/*.mm")
list(SORT _files)

set(_problems "")
set(_units "")
foreach(_file IN LISTS _files)
  _griptruck_unit("${_file}" _unit)
  list(APPEND _units "${_unit}")
  _griptruck_rank("${_unit}" _rank)
  if(_rank EQUAL -1)
    list(APPEND _problems "${_file} belongs to no layer")
    continue()
  endif()
  list(GET GRIPTRUCK_LAYER_ORDER ${_rank} _layer)

  file(STRINGS "${GRIPTRUCK_ROOT}/${_file}" _lines REGEX "\"[^\"]*(${_host_names})")
  foreach(_line IN LISTS _lines)
    string(STRIP "${_line}" _line)
    list(APPEND _problems "${_file} names a plug-in host: ${_line}")
  endforeach()

  cmake_path(GET _file PARENT_PATH _folder)
  file(STRINGS "${GRIPTRUCK_ROOT}/${_file}" _lines REGEX "^[ \t]*#[ \t]*(include|import)[ \t]*[<\"]")
  foreach(_line IN LISTS _lines)
    if(NOT _line MATCHES "^[ \t]*#[ \t]*[a-z]+[ \t]*([<\"])([^>\"]+)[>\"]")
      continue()
    endif()
    set(_quoted "${CMAKE_MATCH_1}")
    set(_include "${CMAKE_MATCH_2}")
    if(_include MATCHES "^griptruck/")
      set(_path "include/${_include}")
    elseif(_quoted STREQUAL "\"" AND EXISTS "${GRIPTRUCK_ROOT}/${_folder}/${_include}")
      # From the text alone: on Windows an absolute path can spell the root in another way, such as a short name.
      cmake_path(SET _path NORMALIZE "${_folder}/${_include}")
    else()
      # A header of the C++ standard library has no extension and no folder.
      set(_known FALSE)
      if(_include MATCHES "^[a-z_]+$")
        set(_known TRUE)
      endif()
      foreach(_pattern IN LISTS GRIPTRUCK_OUTSIDE_HEADERS)
        if(_include MATCHES "^(${_pattern})$")
          set(_known TRUE)
        endif()
      endforeach()
      if(NOT _known)
        list(APPEND _problems "${_file} includes ${_include}, which GRIPTRUCK_OUTSIDE_HEADERS does not list")
      endif()
      continue()
    endif()
    _griptruck_unit("${_path}" _target)
    _griptruck_rank("${_target}" _target_rank)
    if(_target_rank EQUAL -1)
      list(APPEND _problems "${_file} includes ${_include}, which belongs to no layer")
    elseif(_target_rank GREATER _rank)
      list(GET GRIPTRUCK_LAYER_ORDER ${_target_rank} _target_layer)
      list(APPEND _problems "${_file} (${_layer}) includes ${_include} (${_target_layer}, a layer above)")
    endif()
  endforeach()
endforeach()

set(_listed "")
foreach(_layer IN LISTS GRIPTRUCK_LAYER_ORDER)
  foreach(_unit IN LISTS GRIPTRUCK_LAYER_${_layer})
    if(NOT _unit IN_LIST _units)
      list(APPEND _problems "cmake/GripTruckLayers.cmake lists ${_unit}, which has no file")
    endif()
    if(_unit IN_LIST _listed)
      list(APPEND _problems "cmake/GripTruckLayers.cmake lists ${_unit} twice")
    endif()
    list(APPEND _listed "${_unit}")
  endforeach()
endforeach()

if(_problems)
  list(JOIN _problems "\n  " _text)
  message(FATAL_ERROR "The layers are broken:\n  ${_text}\n")
endif()
if(GRIPTRUCK_STAMP)
  file(TOUCH "${GRIPTRUCK_STAMP}")
endif()
