cmake_minimum_required(VERSION 3.19.0)

# Temporary dirty solution to avoid version number duplication.
# This will be cleaned up during CMake refactoring.
set(PARENT_CMAKELISTS_FILE "${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt")
if(EXISTS "${PARENT_CMAKELISTS_FILE}")
file(READ "${PARENT_CMAKELISTS_FILE}" _root_text)
  string(REGEX MATCH "project\\(solarus-engine VERSION ([0-9]+\\.[0-9]+\\.[0-9]+)\\)" _ver_match "${_root_text}")
  if(_ver_match)
    set(PARENT_VERSION "${CMAKE_MATCH_1}")
  else()
    message(FATAL_ERROR "Could not determine parent project version from ${PARENT_CMAKELISTS_FILE}")
  endif()
endif()

project("solarus-launcher"
  LANGUAGES CXX
  VERSION "${PARENT_VERSION}"
  HOMEPAGE_URL "https://www.solarus-games.org"
  DESCRIPTION "Game Launcher for Solarus Quests"
)
message(STATUS "Project name: ${PROJECT_NAME}")
message(STATUS "Project version: ${PARENT_VERSION}")

if(NOT PROJECT_VERSION_TWEAK)
  set(PROJECT_VERSION_TWEAK 0)
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/addGeneralConfig.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/addDefinitions.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/addDependencies.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/addTarget.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/addPlatformConfig.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/addDeploy.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/addPackage.cmake)
