cmake_minimum_required(VERSION 3.10)

# Ensure option() honors normal variables (CMP0077)
# Needed for CMake >= 3.13
if(POLICY CMP0077)
  cmake_policy(SET CMP0077 NEW)
endif()

project(solarus-engine VERSION 2.0.3)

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
