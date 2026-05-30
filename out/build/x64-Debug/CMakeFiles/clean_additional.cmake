# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\EnergyInsightMatrix_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\EnergyInsightMatrix_autogen.dir\\ParseCache.txt"
  "EnergyInsightMatrix_autogen"
  )
endif()
