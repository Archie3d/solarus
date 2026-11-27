cmake_minimum_required(VERSION 3.10)

project("solarus-engine"
  VERSION 2.3.0
  HOMEPAGE_URL "https://www.solarus-games.org"
  DESCRIPTION "Solarus engine"
)

# Generate compile_commands.json for clangd / IDE LSP support (Ninja/Makefile only).
if(NOT CMAKE_GENERATOR MATCHES "Xcode|Visual Studio")
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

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
