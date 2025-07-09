list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/")

find_package(SDL2 "2.0.18" REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_ttf REQUIRED)
find_package(GLM REQUIRED)
find_package(OpenAL REQUIRED)
find_package(Vorbis REQUIRED)
find_package(VorbisFile REQUIRED)
find_package(Ogg REQUIRED)
find_package(ModPlug REQUIRED)
find_package(PhysFS REQUIRED)
if(SOLARUS_USE_LUAJIT)
  find_package(LuaJIT REQUIRED)
else()
  find_package(Lua "5.1" EXACT REQUIRED)
  add_library(Lua::Lua INTERFACE IMPORTED)
  set_target_properties(Lua::Lua
    PROPERTIES
      INTERFACE_INCLUDE_DIRECTORIES "${LUA_INCLUDE_DIR}"
      INTERFACE_LINK_LIBRARIES "${LUA_LIBRARIES}"
  )
endif()
if(SOLARUS_PROFILING)
  find_package(easy_profiler REQUIRED)
endif()

if(SOLARUS_BUILD_EDITOR OR SOLARUS_BUILD_LAUNCHER)
  find_package(Qt6 "6.8" REQUIRED
    COMPONENTS Core Gui OpenGL OpenGLWidgets Widgets
  )

  # Find Qt6LinguistTools within the host path when set.
  # This is required for cross compilation with Qt6 as the module is
  # absent in the target install tree.
  find_package(Qt6LinguistTools QUIET)
  if(NOT Qt6LinguistTools_FOUND AND QT_HOST_PATH)
    find_package(Qt6LinguistTools
      PATHS "${QT_HOST_PATH}" "${QT_HOST_PATH}/lib/cmake"
      NO_CMAKE_FIND_ROOT_PATH NO_DEFAULT_PATH QUIET
    )
  endif()
  if(NOT Qt6LinguistTools_FOUND)
    message(FATAL_ERROR "Required package Qt6LinguistTools could not be found.")
  endif()

  if(SOLARUS_GUI_QLEMENTINE_DIR)
    FetchContent_Declare(qlementine
      SOURCE_DIR "${SOLARUS_GUI_QLEMENTINE_DIR}"
      EXCLUDE_FROM_ALL
    )
  else()
    FetchContent_Declare(qlementine
      GIT_REPOSITORY https://github.com/oclero/qlementine.git
      GIT_TAG        73d1f490e1942c8c140d764844c9d31a1ef0206c
      EXCLUDE_FROM_ALL
    )
  endif()
  FetchContent_MakeAvailable(qlementine)
endif()

add_subdirectory(third-party)
