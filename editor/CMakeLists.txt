message(STATUS "Building Solarus Editor")

set(SOLARUS_EDITOR_APP_ID "org.solarus-games.solarus-editor")
set(SOLARUS_EDITOR_APP_DISPLAY_NAME "Solarus Editor")
set(SOLARUS_EDITOR_DESCRIPTION "Integrated development environment for Solarus.")

set(SOLARUS_EDITOR_ASSETS_DIR "" CACHE STRING "Custom directory for the Solarus Editor assets. The default is typically in the data install destination.")

message(STATUS "Using custom Solarus Editor assets directory: \"${SOLARUS_EDITOR_ASSETS_DIR}\"")

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

include(cmake/SolarusEditorTarget.cmake)
