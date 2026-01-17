message(STATUS "Qt version: ${Qt6_VERSION}")

include(cmake/windows/helpers/QtHelper.cmake)

# Supported languages for translations.
set(SUPPORTED_LANGUAGES en_US fr_FR)

# Standard project setup.
# Handle translations based on Qt version, since some distros may use older Qt6 versions.
if (Qt6_VERSION VERSION_LESS 6.7)
  qt_standard_project_setup()
else()
  qt_standard_project_setup(
    I18N_TRANSLATED_LANGUAGES ${SUPPORTED_LANGUAGES}
    I18N_SOURCE_LANGUAGE en_US
  )
endif()

# Get all sources.
file(GLOB_RECURSE SOURCES
  "${CMAKE_CURRENT_SOURCE_DIR}/sources/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/sources/*.h"
)

# Target.
qt_add_executable(${PROJECT_NAME} MANUAL_FINALIZATION
  ${SOURCES}
  ${CMAKE_CURRENT_BINARY_DIR}/sources/SolarusLauncherConfig.h
)
target_include_directories(${PROJECT_NAME}
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/sources
    ${CMAKE_CURRENT_SOURCE_DIR}/../build/include
    ${CMAKE_CURRENT_BINARY_DIR}/sources
    "${OPENAL_INCLUDE_DIR}"
)

file(GLOB_RECURSE RESOURCES
  "${CMAKE_CURRENT_SOURCE_DIR}/resources/*"
)
qt_add_resources(${PROJECT_NAME} "resources"
  PREFIX "/solarus/launcher/resources"
  BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources"
  FILES
    ${RESOURCES}
)

custom_qt_get_translations_dir(QT_TRANSLATIONS_DIR)

# Add translations with Qt base translations embedded.
custom_qt_add_translations(
  TARGET ${PROJECT_NAME}
  LANGUAGES ${SUPPORTED_LANGUAGES}
  TS_PREFIX "${SOLARUSLAUNCHER_QM_PREFIX}"
  I18N_DIR "${CMAKE_CURRENT_SOURCE_DIR}/i18n"
)

target_link_libraries(${PROJECT_NAME}
  PRIVATE
    Qt6::Widgets
    Qt6::Svg
    Qt6::Network
    qlementine
    qlementine-icons
    solarus
    oclero::QtAppInstanceManager
)
