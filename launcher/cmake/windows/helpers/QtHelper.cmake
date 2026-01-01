include_guard(GLOBAL)

# Get the Qt plugins root directory.
# Returns the path in OUT_QT_PLUGINS_ROOT.
# Usage:
#   custom_qt_get_plugins_root(OUT_QT_PLUGINS_ROOT)
function(custom_qt_get_plugins_root OUT_QT_PLUGINS_ROOT)
  set(QT_PLUGINS_ROOT "")

  if(DEFINED Qt6_DIR)
    get_filename_component(QT_CMAKE_DIR "${Qt6_DIR}" DIRECTORY)
    get_filename_component(QT_LIB_DIR "${QT_CMAKE_DIR}" DIRECTORY)
    set(QT_SHARE_DIR "${QT_LIB_DIR}/../share/qt6")
    file(REAL_PATH "${QT_SHARE_DIR}" QT_SHARE_DIR)
    set(QT_PLUGINS_ROOT "${QT_SHARE_DIR}/plugins")

    # Verify the path exists and contains the platforms directory and qwindows plugin (release or debug).
    if(NOT EXISTS "${QT_PLUGINS_ROOT}")
      set(QT_PLUGINS_ROOT "")
    else()
      set(QT_PLATFORMS_DIR "${QT_PLUGINS_ROOT}/platforms")
      if(NOT EXISTS "${QT_PLATFORMS_DIR}")
        set(QT_PLUGINS_ROOT "")
      else()
        if(NOT EXISTS "${QT_PLATFORMS_DIR}/qwindows.dll" AND NOT EXISTS "${QT_PLATFORMS_DIR}/qwindowsd.dll")
          set(QT_PLUGINS_ROOT "")
        endif()
      endif()
    endif()
  endif()

  # Fallback: try to get the path from the Qt6::Core target location.
  if((NOT QT_PLUGINS_ROOT OR NOT EXISTS "${QT_PLUGINS_ROOT}") AND TARGET Qt6::Core)
    get_target_property(QT_CORE_LOC Qt6::Core IMPORTED_LOCATION_RELEASE)
    if(NOT QT_CORE_LOC)
      get_target_property(QT_CORE_LOC Qt6::Core IMPORTED_LOCATION)
    endif()
    if(QT_CORE_LOC)
      get_filename_component(QT_BIN_DIR "${QT_CORE_LOC}" DIRECTORY)
      get_filename_component(QT_PREFIX_DIR "${QT_BIN_DIR}" DIRECTORY)
      set(QT_PLUGINS_ROOT "${QT_PREFIX_DIR}/share/qt6/plugins")
    endif()
  endif()

  # Normalize path.
  if(QT_PLUGINS_ROOT)
    file(REAL_PATH "${QT_PLUGINS_ROOT}" QT_PLUGINS_ROOT)
  endif()

  set(${OUT_QT_PLUGINS_ROOT} "${QT_PLUGINS_ROOT}" PARENT_SCOPE)
endfunction()


# Deploy minimal Qt runtime dependencies without windeployqt.
# Copies plugin categories next to the executable and writes a qt.conf.
#
# Usage:
#   custom_qt_deploy_runtime(
#     TARGET <target>
#     BIN_DIR <install-relative dir>
#     COMPONENT <cmake component>
#     [PLUGINS_SUBDIR <relative subdir, default "plugins">]
#     [QT_PLUGINS_ROOT <override path to qt6/plugins>]
#   )
function(custom_qt_deploy_runtime)
  set(OPTIONS)
  set(ONE_VALUE_ARGS TARGET BIN_DIR COMPONENT PLUGINS_SUBDIR QT_PLUGINS_ROOT)
  set(MULTI_VALUE_ARGS)
  cmake_parse_arguments(LOCAL "${OPTIONS}" "${ONE_VALUE_ARGS}" "${MULTI_VALUE_ARGS}" ${ARGN})

  if(NOT LOCAL_TARGET)
    message(FATAL_ERROR "TARGET is required")
  endif()
  if(NOT LOCAL_BIN_DIR)
    message(FATAL_ERROR "BIN_DIR is required")
  endif()
  if(NOT LOCAL_COMPONENT)
    message(FATAL_ERROR "COMPONENT is required")
  endif()
  if(NOT LOCAL_PLUGINS_SUBDIR)
    set(LOCAL_PLUGINS_SUBDIR "plugins")
  endif()

  message(VERBOSE "Custom Qt runtime deployment for target: ${LOCAL_TARGET}")
  message(VERBOSE "  Bin dir: ${LOCAL_BIN_DIR}")
  message(VERBOSE "  Component: ${LOCAL_COMPONENT}")
  message(VERBOSE "  Plugins subdir: ${LOCAL_PLUGINS_SUBDIR}")

  # Determine Qt plugins root.
  if(NOT LOCAL_QT_PLUGINS_ROOT)
    custom_qt_get_plugins_root(LOCAL_QT_PLUGINS_ROOT)
  endif()

  # Copy only necessary Qt plugins for Windows.
  if(EXISTS "${LOCAL_QT_PLUGINS_ROOT}")
    message(VERBOSE "Found Qt plugins root: ${LOCAL_QT_PLUGINS_ROOT}")
    # Align with CI packaging: copy only necessary categories.
    set(QT_PLUGIN_CATEGORIES
      generic
      iconengines
      imageformats
      platforms
      networkinformation
      plarforms
      styles
      tls
    )
    # Compute normalized destination for plugins (strip leading "./").
    set(DEST_PLUGINS_DIR "${LOCAL_BIN_DIR}/${LOCAL_PLUGINS_SUBDIR}")
    string(REGEX REPLACE "^\\./" "" DEST_PLUGINS_DIR "${DEST_PLUGINS_DIR}")

    install(CODE "message(\"Installing Qt plugins...\")"
            COMPONENT ${LOCAL_COMPONENT})

    # Copy each plugin category at install time.
    foreach(QT_PLUGIN_CATEGORY IN ITEMS ${QT_PLUGIN_CATEGORIES})
      if(EXISTS "${LOCAL_QT_PLUGINS_ROOT}/${QT_PLUGIN_CATEGORY}")
        install(CODE "message(VERBOSE \"Installing Qt plugins from: ${LOCAL_QT_PLUGINS_ROOT}/${QT_PLUGIN_CATEGORY}\")"
                COMPONENT ${LOCAL_COMPONENT})

        install(DIRECTORY "${LOCAL_QT_PLUGINS_ROOT}/${QT_PLUGIN_CATEGORY}"
                DESTINATION "${DEST_PLUGINS_DIR}"
                COMPONENT ${LOCAL_COMPONENT}
        )
      endif()
    endforeach()

    install(CODE "message(\"Done installing Qt plugins.\")"
            COMPONENT ${LOCAL_COMPONENT})

    # Generate qt.conf.
    set(DEST_BIN_DIR "${LOCAL_BIN_DIR}")
    string(REGEX REPLACE "^\\./" "" DEST_BIN_DIR "${DEST_BIN_DIR}")

    set(QT_CONF_SOURCE "${CMAKE_CURRENT_BINARY_DIR}/${LOCAL_TARGET}_qt.conf")
    set(QT_CONF_PLUGINS_SUBDIR "${LOCAL_PLUGINS_SUBDIR}")
    configure_file("${CMAKE_CURRENT_LIST_DIR}/helpers/qt.conf.in" "${QT_CONF_SOURCE}" @ONLY)

    message(VERBOSE "Will install qt.conf to: ${DEST_BIN_DIR}/qt.conf")
    install(FILES "${QT_CONF_SOURCE}"
            DESTINATION "${DEST_BIN_DIR}"
            RENAME "qt.conf"
            COMPONENT ${LOCAL_COMPONENT})

    install(CODE "message(\"Done installing qt.conf file.\")"
            COMPONENT ${LOCAL_COMPONENT})
  else()
    message(WARNING "Qt plugins root not found. Skipping Qt plugin deployment.")
  endif()
endfunction()


