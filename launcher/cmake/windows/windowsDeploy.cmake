# Choose where runtime binaries (exe/dll) should be installed.
# Use a single variable to keep Qt + MinGW deploy scripts in sync.
set(SOLARUSLAUNCHER_RUNTIME_DESTINATION "." CACHE STRING "Install destination for runtime binaries on Windows")

install(TARGETS ${PROJECT_NAME}
  LIBRARY DESTINATION ${SOLARUSLAUNCHER_RUNTIME_DESTINATION} COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME}
  RUNTIME DESTINATION ${SOLARUSLAUNCHER_RUNTIME_DESTINATION} COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME}
)

# Also install the Solarus runtime DLL if available.
if(TARGET solarus)
  get_target_property(SOLARUS_LIB_TYPE solarus TYPE)
  if(SOLARUS_LIB_TYPE STREQUAL "SHARED_LIBRARY" OR SOLARUS_LIB_TYPE STREQUAL "MODULE_LIBRARY")
    install(FILES $<TARGET_FILE:solarus>
      DESTINATION ${SOLARUSLAUNCHER_RUNTIME_DESTINATION} COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME}
    )
  endif()
endif()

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

# Generate deployment script using MinGW helper, that installs MinGW runtime dependencies.
if(MINGW)
  include(cmake/windows/helpers/MinGwHelper.cmake)

  mingw_generate_deploy_script(
    TARGET ${PROJECT_NAME}
    BIN_DIR ${SOLARUSLAUNCHER_RUNTIME_DESTINATION}
    OUTPUT_SCRIPT MINGW_DEPLOY_SCRIPT
  )
  if(MINGW_DEPLOY_SCRIPT)
    install(SCRIPT "${MINGW_DEPLOY_SCRIPT}" COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME})
  endif()
endif()
