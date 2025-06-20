cmake_minimum_required(VERSION 3.12...4.0)

project(solarus
  VERSION 2.0.1
  DESCRIPTION "A lightweight, multiplatform, free and open-source 2D game engine."
  HOMEPAGE_URL "https://solarus-games.org"
  LANGUAGES C CXX
)
if(NOT PROJECT_VERSION_TWEAK)
  set(PROJECT_VERSION_TWEAK 0)
endif()

# Set additional global project metadata.
string(TIMESTAMP SOLARUS_BUILD_YEAR "%Y")
set(SOLARUS_ORGANIZATION "Solarus Labs")
set(SOLARUS_COPYRIGHT "© 2006-${SOLARUS_BUILD_YEAR} ${SOLARUS_ORGANIZATION}")

# Organize targets into folders for compatible generators, e.g. Xcode and Visual Studio.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(cmake/AddGitRevision.cmake)
include(cmake/AddInstallDirs.cmake)
include(cmake/AddOptions.cmake)
include(cmake/AddCompilationFlags.cmake)
include(cmake/AddCodeCoverage.cmake)
include(cmake/AddDependencies.cmake)
include(cmake/AddDefines.cmake)
include(cmake/AddConfigurationHeader.cmake)
include(cmake/AddSolarusLibrary.cmake)
include(cmake/AddInstallTargets.cmake)
include(cmake/AddUninstallTargets.cmake)
include(cmake/AddUnitTests.cmake)
include(cmake/AddCLI.cmake)
