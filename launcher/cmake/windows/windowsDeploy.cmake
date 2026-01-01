# Choose where runtime binaries (exe/dll) should be installed.
# Use a single variable to keep Qt + MinGW deploy scripts in sync.
set(SOLARUSLAUNCHER_RUNTIME_DESTINATION "." CACHE STRING "Install destination for runtime binaries on Windows")

install(TARGETS ${PROJECT_NAME}
  LIBRARY DESTINATION ${SOLARUSLAUNCHER_RUNTIME_DESTINATION} COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME}
  RUNTIME DESTINATION ${SOLARUSLAUNCHER_RUNTIME_DESTINATION} COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME}
)

## Qt runtime deployment.
include(cmake/windows/helpers/QtHelper.cmake)

# If we are cross-compiling for Windows from Linux with MinGW/MSYS2, windeployqt is not available.
# We fallback to a minimal deployment that only copies Qt plugins next to the executable.
# This is sufficient for Solarus Launcher, which does not use advanced Qt features.
# To get always the same builds, wheither cross-compiled or not, we should enable this option.
set(SOLARUSLAUNCHER_CUSTOM_WINDEPLOYQT ON CACHE BOOL "Enable custom Qt deployment instead of using windeployqt")

if(SOLARUSLAUNCHER_CUSTOM_WINDEPLOYQT)
  message(STATUS "Qt deployment: using custom script instead of windeployqt")

  custom_qt_deploy_runtime(
    TARGET ${PROJECT_NAME}
    BIN_DIR ${SOLARUSLAUNCHER_RUNTIME_DESTINATION}
    COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME}
  )
else()
  message(STATUS "Qt deployment: using windeployqt")

  # Generate deployment script using Qt deployment tool, that installs Qt runtime dependencies.
  qt_generate_deploy_script(
    TARGET ${PROJECT_NAME}
    OUTPUT_SCRIPT DEPLOY_SCRIPT
    CONTENT [=[
  qt_deploy_runtime_dependencies(
    EXECUTABLE \"$<TARGET_FILE:${PROJECT_NAME}>\"
    BIN_DIR "${SOLARUSLAUNCHER_RUNTIME_DESTINATION}"
    GENERATE_QT_CONF
    # VERBOSE
    DEPLOY_TOOL_OPTIONS "--no-translations" "--no-system-d3d-compiler" "--no-system-dxc-compiler"
  )
  ]=])

  if(DEPLOY_SCRIPT)
    install(SCRIPT "${DEPLOY_SCRIPT}" COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME})
  endif()
endif()

# Generate deployment script using MinGW helper, that installs MinGW runtime dependencies.
if(MINGW)
  include(cmake/windows/helpers/MinGwHelper.cmake)

  mingw_generate_deploy_script(
    TARGET ${PROJECT_NAME}
    BIN_DIR ${SOLARUSLAUNCHER_RUNTIME_DESTINATION}
    OUTPUT_SCRIPT MINGW_DEPLOY_SCRIPT
    EXTRA_DIRS engine
  )
  if(MINGW_DEPLOY_SCRIPT)
    install(SCRIPT "${MINGW_DEPLOY_SCRIPT}" COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME})
  endif()
endif()
