add_executable(solarus-editor)

include(cmake/SolarusEditorSources.cmake)
include(cmake/SolarusEditorQtResources.cmake)

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/src/config.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/src/config.h"
)
target_sources(solarus-editor
  PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/src/config.h"
)

target_link_libraries(solarus-editor
  PRIVATE
    SDL2::SDL2main
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    qlementine
    solarus
)

target_include_directories(solarus-editor
  PRIVATE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/src>"
)

target_compile_definitions(solarus-editor
  PRIVATE
    $<$<BOOL:${SOLARUS_EDITOR_ASSETS_DIR}>:SOLARUS_EDITOR_ASSETS_DIR=\"${SOLARUS_EDITOR_ASSETS_DIR}\">
    $<$<BOOL:${CMAKE_INSTALL_FULL_DATADIR}>:SOLARUS_EDITOR_DATA_DIR=\"${CMAKE_INSTALL_FULL_DATADIR}/solarus-editor\">
    $<$<BOOL:${SOLARUS_GUI_NO_NATIVE_DIALOGS}>:SOLARUS_GUI_NO_NATIVE_DIALOGS>
)

set(QT_I18N_TRANSLATED_LANGUAGES es fr zh_CN zh_TW)
qt_add_translations(solarus-editor
  TS_FILE_BASE solarus-editor
  TS_FILE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/i18n"
)

install(TARGETS solarus-editor
  ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(DIRECTORY
  DESTINATION "${CMAKE_INSTALL_DATADIR}/solarus-editor"
)

if(NOT SOLARUS_EDITOR_ASSETS_DIR)
  install(DIRECTORY
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/solarus-editor"
  )
endif()

if(APPLE)
  set_target_properties(solarus-editor
    PROPERTIES
      MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/res/Info.plist"
      MACOSX_BUNDLE_BUNDLE_NAME "${SOLARUS_EDITOR_APP_DISPLAY_NAME}"
      MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
      MACOSX_BUNDLE_GUI_IDENTIFIER "${SOLARUS_EDITOR_APP_ID}"
      MACOSX_BUNDLE_COPYRIGHT "${SOLARUS_COPYRIGHT}"
      MACOSX_BUNDLE_ICON_FILE "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.icns"
      MACOSX_BUNDLE TRUE
      XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED OFF
      XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
      XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual"
      XCODE_ATTRIBUTE_CODE_SIGN_INJECT_BASE_ENTITLEMENTS OFF
      XCODE_ATTRIBUTE_OTHER_CODE_SIGN_FLAGS ""
  )

  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/res/Info.plist.in"
    "${CMAKE_CURRENT_BINARY_DIR}/res/Info.plist"
  )
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/res/solarus-editor.icns"
    "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.icns"
    COPYONLY
  )
  set_source_files_properties(
    "${CMAKE_CURRENT_BINARY_DIR}/res/Info.plist"
    PROPERTIES
      OBJECT_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.icns"
  )
  set_source_files_properties(
    "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.icns"
    PROPERTIES
      MACOSX_PACKAGE_LOCATION "Resources"
  )
  target_sources(solarus-editor
    PRIVATE
      "${CMAKE_CURRENT_BINARY_DIR}/res/Info.plist"
      "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.icns"
  )
endif()

if(UNIX AND NOT APPLE)
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/res/solarus-editor.desktop.in"
    "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.desktop"
  )
  install(FILES "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.desktop"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
    RENAME "${SOLARUS_EDITOR_APP_ID}.desktop"
  )
  install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/res/solarus-editor.svg"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
    RENAME "${SOLARUS_EDITOR_APP_ID}.svg"
  )
  install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/res/solarus-editor-symbolic.svg"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/symbolic/apps"
    RENAME "${SOLARUS_EDITOR_APP_ID}-symbolic.svg"
  )
  foreach(SIZE IN ITEMS 16 20 24 32 40 48)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/qt-res/app_icon/solarus-editor-${SIZE}.png"
      DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/${SIZE}x${SIZE}/apps"
      RENAME "${SOLARUS_EDITOR_APP_ID}.png"
    )
  endforeach()
  install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/qt-res/app_icon/solarus-editor-512.png"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/pixmaps"
    RENAME "${SOLARUS_EDITOR_APP_ID}.png"
  )
endif()

if(WIN32)
  set_target_properties(solarus-editor PROPERTIES WIN32_EXECUTABLE TRUE)

  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/res/solarus-editor.rc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.rc"
  )
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/res/solarus-editor.ico"
    "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.ico"
    COPYONLY
  )
  set_source_files_properties(
    "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.rc"
    PROPERTIES
      OBJECT_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.ico"
  )
  target_sources(solarus-editor
    PRIVATE
      "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-editor.rc"
  )
endif()
