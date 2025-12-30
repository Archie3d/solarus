# Find Qt.
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg Network LinguistTools)
if (NOT Qt6LinguistTools_FOUND AND QT_HOST_PATH)
  find_package(Qt6LinguistTools "6.4"
               PATHS "${QT_HOST_PATH}" "${QT_HOST_PATH}/lib/cmake"
               NO_CMAKE_FIND_ROOT_PATH NO_DEFAULT_PATH QUIET)
endif()
if (NOT Qt6LinguistTools_FOUND)
  message(FATAL_ERROR "CMake module Qt6LinguistTools could not be found.")
endif()
if (Qt6_VERSION VERSION_LESS 6.4)
  message(FATAL_ERROR "At least Qt 6.4 is needed for this project.")
endif()

# ------------------------------------------------------------------------------

include(FetchContent)

# ------------------------------------------------------------------------------

# Qlementine-Icons: an SVG icon library made for Qt.
FetchContent_Declare(qlementine-icons
  GIT_REPOSITORY "https://github.com/oclero/qlementine-icons.git"
  GIT_TAG v1.13.0
  EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(qlementine-icons)
set_target_properties(qlementine-icons
  PROPERTIES
    FOLDER dependencies
)

# ------------------------------------------------------------------------------

# Qlementine: the QStyle library to have a modern look n' feel.
FetchContent_Declare(qlementine
  GIT_REPOSITORY "https://github.com/oclero/qlementine.git"
  GIT_TAG v1.4.1
  EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(qlementine)
set_target_properties(qlementine
  PROPERTIES
    FOLDER dependencies
)

# ------------------------------------------------------------------------------

# QtAppInstanceManager: a library to manage multiple instances of a Qt application.
FetchContent_Declare(QtAppInstanceManager
 GIT_REPOSITORY "https://github.com/oclero/qtappinstancemanager.git"
 GIT_TAG v1.3.1
 EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(QtAppInstanceManager)
set_target_properties(QtAppInstanceManager
  PROPERTIES
    FOLDER dependencies
)

# ------------------------------------------------------------------------------

# Solarus: the engine.
option(SOLARUSLAUNCHER_BUILD_ENGINE "Build Solarus engine lib from source" ON)
if(SOLARUSLAUNCHER_BUILD_ENGINE)
  # Configure Solarus to be built as part of this build.
  set(SOLARUS_TESTS_INSTALL OFF)
  set(SOLARUS_CLI OFF)
  add_subdirectory("${CMAKE_SOURCE_DIR}/.." "${CMAKE_BINARY_DIR}/engine")

  set_target_properties(solarus
    PROPERTIES
      FOLDER dependencies
  )

  message(STATUS "Solarus engine: Building from source")
  message(STATUS "Solarus version: ${PROJECT_VERSION}")

  # Disable warnings when building Solarus.
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    target_compile_options(solarus PRIVATE -w)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(solarus PRIVATE /w)
  endif()
else()
  # Ensure that Solarus is found, one way or another.
  find_package(OpenAL REQUIRED)
  find_package(Solarus 2.0 REQUIRED)
  message(STATUS "Solarus engine: Using pre-built from system")
  message(STATUS "Solarus version: ${SOLARUS_VERSION}")
endif()
