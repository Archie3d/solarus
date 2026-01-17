set(SOLARUSLAUNCHER_DEPLOY_ENABLED ON CACHE BOOL "Enable runtime dependencies deployment")

# Configure deployement for each platform.
if(SOLARUSLAUNCHER_DEPLOY_ENABLED)
  message(STATUS "Runtime dependencies deployment: enabled")
  if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/macOS/macOSDeploy.cmake)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/windows/windowsDeploy.cmake)
  endif()
else()
  message(STATUS "Runtime dependencies deployment: disabled")
endif()
