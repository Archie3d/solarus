if(APPLE AND NOT TARGET WrapOpenGL::WrapOpenGL)
  # Qt's FindWrapOpenGL links the AGL framework, which recent macOS SDKs no longer ship.
  find_package(OpenGL REQUIRED)
  add_library(WrapOpenGL::WrapOpenGL INTERFACE IMPORTED)
  target_link_libraries(WrapOpenGL::WrapOpenGL INTERFACE "-framework OpenGL")
  set(WrapOpenGL_FOUND ON)
endif()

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
option(SOLARUS_USE_LOCAL_QLEMENTINE "Use a local build of Qlementine instead of FetchContent download" OFF)
option(SOLARUS_USE_LOCAL_QLEMENTINE_ICONS "Use a local build of Qlementine-icons instead of FetchContent download" OFF)
option(SOLARUS_USE_LOCAL_QTAPPINSTANCEMANAGER "Use a local build of QtAppInstanceManager instead of FetchContent download" OFF)

# ------------------------------------------------------------------------------

if(SOLARUS_USE_LOCAL_QLEMENTINE_ICONS)
  set(SOLARUS_QLEMENTINE_ICONS_LOCAL_PATH "" CACHE PATH "Path to the local Qlementine-icons source directory")
  # Check if the provided path is valid.
  if(NOT IS_DIRECTORY "${SOLARUS_QLEMENTINE_ICONS_LOCAL_PATH}")
    message(FATAL_ERROR "SOLARUS_QLEMENTINE_ICONS_LOCAL_PATH is set to '${SOLARUS_QLEMENTINE_ICONS_LOCAL_PATH}' but it's not a valid directory. Please provide the correct path to your local qlementine-icons clone.")
  else()
    set(Qlementine_SOURCE_DIR ${SOLARUS_QLEMENTINE_ICONS_LOCAL_PATH})
    message(STATUS "Using local Qlementine-icons source from: ${SOLARUS_QLEMENTINE_ICONS_LOCAL_PATH}")
  endif()
  FetchContent_Declare(
    qlementine-icons
    SOURCE_DIR "${SOLARUS_QLEMENTINE_ICONS_LOCAL_PATH}"
    EXCLUDE_FROM_ALL
  )
else()
# Qlementine-Icons: an SVG icon library made for Qt.
FetchContent_Declare(qlementine-icons
  GIT_REPOSITORY "https://github.com/oclero/qlementine-icons.git"
  GIT_TAG v1.13.0
  EXCLUDE_FROM_ALL
)
endif()
FetchContent_MakeAvailable(qlementine-icons)
set_target_properties(qlementine-icons
  PROPERTIES
    FOLDER dependencies
)

# ------------------------------------------------------------------------------

if(SOLARUS_USE_LOCAL_QLEMENTINE)
  set(SOLARUS_QLEMENTINE_LOCAL_PATH "" CACHE PATH "Path to the local Qlementine source directory")
  # Check if the provided path is valid.
  if(NOT IS_DIRECTORY "${SOLARUS_QLEMENTINE_LOCAL_PATH}")
    message(FATAL_ERROR "SOLARUS_QLEMENTINE_LOCAL_PATH is set to '${SOLARUS_QLEMENTINE_LOCAL_PATH}' but it's not a valid directory. Please provide the correct path to your local qlementine clone.")
  else()
    set(Qlementine_SOURCE_DIR ${SOLARUS_QLEMENTINE_LOCAL_PATH})
    message(STATUS "Using local Qlementine source from: ${SOLARUS_QLEMENTINE_LOCAL_PATH}")
  endif()
  FetchContent_Declare(
    qlementine
    SOURCE_DIR "${SOLARUS_QLEMENTINE_LOCAL_PATH}"
    EXCLUDE_FROM_ALL
  )
else()
# Qlementine: the QStyle library to have a modern look n' feel.
FetchContent_Declare(qlementine
  GIT_REPOSITORY "https://github.com/oclero/qlementine.git"
  GIT_TAG v1.4.1
  EXCLUDE_FROM_ALL
)
endif()
FetchContent_MakeAvailable(qlementine)
set_target_properties(qlementine
  PROPERTIES
    FOLDER dependencies
)

# ------------------------------------------------------------------------------

if(SOLARUS_USE_LOCAL_QTAPPINSTANCEMANAGER)
  set(SOLARUS_QTAPPINSTANCEMANAGER_LOCAL_PATH "" CACHE PATH "Path to the local QtAppInstanceManager source directory")
  # Check if the provided path is valid.
  if(NOT IS_DIRECTORY "${SOLARUS_QTAPPINSTANCEMANAGER_LOCAL_PATH}")
    message(FATAL_ERROR "SOLARUS_QTAPPINSTANCEMANAGER_LOCAL_PATH is set to '${SOLARUS_QTAPPINSTANCEMANAGER_LOCAL_PATH}' but it's not a valid directory. Please provide the correct path to your local QtAppInstanceManager clone.")
  else()
    set(QtAppInstanceManager_SOURCE_DIR ${SOLARUS_QTAPPINSTANCEMANAGER_LOCAL_PATH})
    message(STATUS "Using local QtAppInstanceManager source from: ${SOLARUS_QTAPPINSTANCEMANAGER_LOCAL_PATH}")
  endif()
  FetchContent_Declare(
    QtAppInstanceManager
    SOURCE_DIR "${SOLARUS_QTAPPINSTANCEMANAGER_LOCAL_PATH}"
    EXCLUDE_FROM_ALL
  )
else()
# QtAppInstanceManager: a library to manage multiple instances of a Qt application.
FetchContent_Declare(QtAppInstanceManager
 GIT_REPOSITORY "https://github.com/oclero/qtappinstancemanager.git"
 GIT_TAG v1.3.1
 EXCLUDE_FROM_ALL
)
endif()
FetchContent_MakeAvailable(QtAppInstanceManager)
set_target_properties(QtAppInstanceManager
  PROPERTIES
    FOLDER dependencies
)

# ------------------------------------------------------------------------------

# Solarus: the engine.
# If this flag is set, CMake will download Solarus from its git repository
# instead of using a locally pre-built version.
set(SOLARUS_FETCHCONTENT OFF CACHE BOOL "Enable downloading of Solarus from its git repository")
set(SOLARUS_CLI OFF)
if(SOLARUS_FETCHCONTENT)
  message(STATUS "Solarus: Fetching from git repository")
  set(SOLARUS_DEPLOYMENT ${CMAKE_OSX_DEPLOYMENT_TARGET})
  set(SOLARUS_FILE_LOGGING OFF)
  FetchContent_Declare(solarus
    GIT_REPOSITORY "https://gitlab.com/solarus-games/solarus.git"
    GIT_TAG v2.0.0
  )
  FetchContent_MakeAvailable(solarus)
  set_target_properties(solarus
    PROPERTIES
      FOLDER dependencies
  )
  # Disable warnings for Solarus.
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    target_compile_options(solarus PRIVATE -w)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(solarus PRIVATE /w)
  endif()
else()
  # Ensure that Solarus is found, one way or another.
  message(STATUS "Solarus: Using from system")
  find_package(OpenAL REQUIRED)
  find_package(Solarus REQUIRED)
endif()
