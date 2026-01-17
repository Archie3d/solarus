# Configure build for each platform.
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/macOS/macOSConfig.cmake)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/windows/windowsConfig.cmake)
elseif(UNIX AND NOT APPLE AND NOT MINGW)
  include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/linux/linuxConfig.cmake)
endif()
