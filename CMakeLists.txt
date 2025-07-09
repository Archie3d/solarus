cmake_minimum_required(VERSION 3.12...4.0)

project(solarus VERSION 2.0.2 LANGUAGES C CXX)

include(CheckFunctionExists)
include(CheckCXXSymbolExists)
include(CheckIncludeFiles)
include(FetchContent)

# Configure global project metadata.
string(TIMESTAMP SOLARUS_BUILD_YEAR "%Y")
set(SOLARUS_DESCRIPTION "A lightweight, multiplatform, free and open-source 2D game engine.")
set(SOLARUS_ORGANIZATION "Solarus Labs")
set(SOLARUS_ORGANIZATION_DOMAIN "solarus-games.org")
set(SOLARUS_COPYRIGHT "© 2006-${SOLARUS_BUILD_YEAR} ${SOLARUS_ORGANIZATION}")
set(SOLARUS_HOMEPAGE_URL "https://${SOLARUS_ORGANIZATION_DOMAIN}")

# Configure component building options.
option(SOLARUS_BUILD_CLI "Build the Solarus command-line interface (CLI)." ON)
option(SOLARUS_BUILD_EDITOR "Build the Solarus Editor." ON)
option(SOLARUS_BUILD_LAUNCHER "Build the Solarus Launcher." ON)

# Configure Solarus engine build-time options.
option(SOLARUS_FILE_LOGGING "Build with error file logging support." ON)
option(SOLARUS_GL_ES "Build with OpenGL ES implementation instead of OpenGL." OFF)
option(SOLARUS_USE_LUAJIT "Build with LuaJIT instead of Lua." ON)
option(SOLARUS_LUA_WIN_UNICODE_WORKAROUND "Build with Lua workaround for Unicode filenames on Windows." ON)
option(SOLARUS_OPENAL_EXTENSIONS_RECONNECT "Build with OpenAL extensions for audio device reconnection." ON)
option(SOLARUS_CODE_COVERAGE "Build with code coverage instrumentation." OFF)
option(SOLARUS_PROFILING "Build with easy_profiler support." OFF)
option(SOLARUS_GAMECONTROLLERDB_INSTALL "Install bundled SDL Game Controller database file." ON)

# Configure GUI components build-time options.
option(SOLARUS_GUI_NO_NATIVE_DIALOGS "Build without native OS dialogs support in GUI components." OFF)

# Configure customizable Solarus engine build-time definitions.
set(SOLARUS_APP_ID "" CACHE STRING "Custom Application ID for the window system on Linux/Wayland. The default is typically \"org.solarus-games.solarus\".")
set(SOLARUS_BASE_WRITE_DIR "" CACHE STRING "Custom base directory for writing files. The default is typically the user's home directory.")
set(SOLARUS_WRITE_DIR "" CACHE STRING "Custom directory for writing savegames, relative to the base write directory. The default is typically \".solarus\".")
set(SOLARUS_DEFAULT_QUEST "" CACHE STRING "Custom default file or directory of a quest to launch if none is specified at runtime. The default is the current directory.")
set(SOLARUS_DEFAULT_QUEST_WIDTH "" CACHE STRING "Custom default width in pixels for the quest screen display. The default is typically 320px.")
set(SOLARUS_DEFAULT_QUEST_HEIGHT "" CACHE STRING "Custom default height in pixels for the quest screen display. The default is typically 240px.")

# Configure customizable GUI components definitions.
set(SOLARUS_GUI_QLEMENTINE_DIR "" CACHE STRING "Custom Qlementine directory for GUI components. The default is to fetch Qlementine from its online repository.")

# Global project configuration, only applied when configuring as a top-level project.
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)

  if(NOT CMAKE_BUILD_TYPE)
    message(STATUS "Setting build type to 'Release' as none was specified")
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
      "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
  endif()
  if(NOT BUILD_SHARED_LIBS)
    message(STATUS "Setting for building shared libraries as no preference was specified")
    set(BUILD_SHARED_LIBS ON CACHE BOOL "Choose if building static or shared libraries." FORCE)
  endif()

  set_property(GLOBAL PROPERTY AUTOGEN_TARGETS_FOLDER CMakeAutogenTargets)
  set_property(GLOBAL PROPERTY USE_FOLDERS ON)

  include(CTest)
endif()

# Check minimum CMake version required when building the editor or launcher components.
if(SOLARUS_BUILD_EDITOR OR SOLARUS_BUILD_LAUNCHER)
  if(CMAKE_VERSION VERSION_LESS "3.14")
    message(FATAL_ERROR
      "Building the Solarus Editor or Solarus Launcher component requires CMake version "
      "3.14 or higher. The current CMake version is ${CMAKE_VERSION}."
    )
  endif()
endif()

# Get current Git repository revision (short hash of current HEAD).
find_package(Git QUIET)
if(GIT_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git/index")
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE SOLARUS_GIT_REVISION
    ERROR_QUIET
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )
endif()

# Check for mkstemp() function and unistd.h header.
# mkstemp() and close() are safer than tmpnam(), but they are POSIX only.
check_function_exists(mkstemp HAVE_MKSTEMP_FUNCTION)
check_cxx_symbol_exists(mkstemp cstdlib HAVE_MKSTEMP_SYMBOL)
check_include_files(unistd.h HAVE_UNISTD_H)
if(HAVE_MKSTEMP_FUNCTION AND HAVE_MKSTEMP_SYMBOL AND HAVE_UNISTD_H)
  set(SOLARUS_USE_MKSTEMP ON)
endif()

# Use GNU standard installation directories.
include(GNUInstallDirs)

# Configure dependencies.
include(cmake/Dependencies.cmake)

# Display configuration summary for the Solarus engine.
message(STATUS "Build with error file logging support: ${SOLARUS_FILE_LOGGING}")
message(STATUS "Build with OpenGL ES implementation instead of OpenGL: ${SOLARUS_GL_ES}")
message(STATUS "Build with LuaJIT instead of Lua: ${SOLARUS_USE_LUAJIT}")
message(STATUS "Build with Lua workaround for Unicode filenames on Windows: ${SOLARUS_LUA_WIN_UNICODE_WORKAROUND}")
message(STATUS "Build with OpenAL extensions for audio device reconnection: ${SOLARUS_OPENAL_EXTENSIONS_RECONNECT}")
message(STATUS "Build with code coverage instrumentation: ${SOLARUS_CODE_COVERAGE}")
message(STATUS "Build with easy_profiler support: ${SOLARUS_PROFILING}")
message(STATUS "Install bundled SDL Game Controller database file: ${SOLARUS_GAMECONTROLLERDB_INSTALL}")
message(STATUS "Build without native OS dialogs support in GUI components: ${SOLARUS_GUI_NO_NATIVE_DIALOGS}")
message(STATUS "Using custom Application ID for the window system on Linux/Wayland: \"${SOLARUS_APP_ID}\"")
message(STATUS "Using custom base write directory: \"${SOLARUS_BASE_WRITE_DIR}\"")
message(STATUS "Using custom savegames write directory: \"${SOLARUS_WRITE_DIR}\"")
message(STATUS "Using custom default quest file or directory: \"${SOLARUS_DEFAULT_QUEST}\"")
message(STATUS "Using custom default quest width (px): \"${SOLARUS_DEFAULT_QUEST_WIDTH}\"")
message(STATUS "Using custom default quest height (px): \"${SOLARUS_DEFAULT_QUEST_HEIGHT}\"")
message(STATUS "Using custom Qlementine directory for GUI components: \"${SOLARUS_GUI_QLEMENTINE_DIR}\"")
message(STATUS "Using Git revision: \"${SOLARUS_GIT_REVISION}\"")
message(STATUS "Using mkstemp() for temporary file name generation: ${SOLARUS_USE_MKSTEMP}")
message(STATUS "Using binaries install destination: ${CMAKE_INSTALL_FULL_BINDIR}")
message(STATUS "Using libraries install destination: ${CMAKE_INSTALL_FULL_LIBDIR}")
message(STATUS "Using headers install destination: ${CMAKE_INSTALL_FULL_INCLUDEDIR}")
message(STATUS "Using data install destination: ${CMAKE_INSTALL_FULL_DATADIR}")
message(STATUS "Using manpages install destination: ${CMAKE_INSTALL_FULL_MANDIR}")

# Configure components to build.
include(cmake/SolarusTarget.cmake)
if(SOLARUS_BUILD_CLI)
  add_subdirectory(cli)
endif()
if(SOLARUS_BUILD_EDITOR)
  add_subdirectory(editor)
endif()

# Configure testing suite.
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME AND BUILD_TESTING)
  add_subdirectory(tests)
endif()

# Configure a custom command target for uninstalling Solarus and its components.
if(NOT TARGET uninstall)
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/cmake_uninstall.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
    @ONLY
  )
  add_custom_target(uninstall
    COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
  )
endif()
