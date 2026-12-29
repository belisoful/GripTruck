# The layers of GripTruck, from the lowest to the highest. The build makes one static library of each,
# and GripTruckCheckLayers.cmake checks the includes against these lists.
#
# A name is a unit: its path under include/griptruck/ or src/, without the extension. A unit in mac/, win/,
# or linux/ builds on that system only and obeys the rule of the layer that lists it.

set(GRIPTRUCK_LAYER_ORDER base values gpu views features stores)

set(GRIPTRUCK_LAYER_base
  core/Namespace
  core/Version
)
set(GRIPTRUCK_LAYER_values)
set(GRIPTRUCK_LAYER_gpu)
set(GRIPTRUCK_LAYER_views)
set(GRIPTRUCK_LAYER_features)
set(GRIPTRUCK_LAYER_stores)

# Every header from outside that a file may include, as regular expressions for the whole name. The standard
# library needs no entry. A header of a plug-in host never gets one.
set(GRIPTRUCK_OUTSIDE_HEADERS)
