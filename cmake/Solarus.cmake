add_library(solarus)

include(cmake/SolarusSources.cmake)

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/include/solarus/config.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/include/solarus/config.h"
)
target_sources(solarus
  PUBLIC
    "${CMAKE_CURRENT_BINARY_DIR}/include/solarus/config.h"
)

target_link_libraries(solarus
  PUBLIC
    SDL2::SDL2
    SDL2_image::SDL2_image
    SDL2_ttf::SDL2_ttf
    glm::glm
    OpenAL::OpenAL
    PhysFS::PhysFS
    Vorbis::File
    Vorbis::Vorbis
    Ogg::Ogg
    ModPlug::ModPlug
    Glad::Glad
    SNES_SPC::SNES_SPC
    HQX::HQX
)

target_include_directories(solarus
  PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
    "$<INSTALL_INTERFACE:include>"
)

target_compile_definitions(solarus
  PUBLIC
    GLM_ENABLE_EXPERIMENTAL
    $<$<BOOL:${SOLARUS_FILE_LOGGING}>:SOLARUS_FILE_LOGGING>
    $<$<BOOL:${SOLARUS_GL_ES}>:SOLARUS_GL_ES>
    $<$<BOOL:${SOLARUS_APP_ID_ORG}>:SOLARUS_APP_ID_ORG=\"${SOLARUS_APP_ID_ORG}\">
    $<$<BOOL:${SOLARUS_BASE_WRITE_DIR}>:SOLARUS_BASE_WRITE_DIR=\"${SOLARUS_BASE_WRITE_DIR}\">
    $<$<BOOL:${SOLARUS_WRITE_DIR}>:SOLARUS_WRITE_DIR=\"${SOLARUS_WRITE_DIR}\">
    $<$<BOOL:${SOLARUS_DEFAULT_QUEST}>:SOLARUS_DEFAULT_QUEST=\"${SOLARUS_DEFAULT_QUEST}\">
    $<$<BOOL:${SOLARUS_DEFAULT_QUEST_WIDTH}>:SOLARUS_DEFAULT_QUEST_WIDTH=${SOLARUS_DEFAULT_QUEST_WIDTH}>
    $<$<BOOL:${SOLARUS_DEFAULT_QUEST_HEIGHT}>:SOLARUS_DEFAULT_QUEST_HEIGHT=${SOLARUS_DEFAULT_QUEST_HEIGHT}>
    $<$<BOOL:${SOLARUS_DATADIR_PATH}>:SOLARUS_DATADIR_PATH=\"${CMAKE_INSTALL_FULL_DATADIR}/solarus\">
    $<$<BOOL:${SOLARUS_OPENAL_EXTENSIONS_RECONNECT}>:SOLARUS_OPENAL_EXTENSIONS_RECONNECT>
    $<$<BOOL:${SOLARUS_PROFILING}>:SOLARUS_PROFILING>
)

set_target_properties(solarus PROPERTIES
  VERSION "${PROJECT_VERSION}"
  SOVERSION "${PROJECT_VERSION_MAJOR}"
)

install(TARGETS solarus
  ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(DIRECTORY
  "${CMAKE_CURRENT_BINARY_DIR}/include/solarus"
  "${CMAKE_CURRENT_SOURCE_DIR}/include/solarus"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
  FILES_MATCHING PATTERN "*.h" PATTERN "*.inl"
)

install(DIRECTORY
  DESTINATION "${CMAKE_INSTALL_DATADIR}/solarus"
)

if(CMAKE_DL_LIBS)
  target_link_libraries(solarus PUBLIC "${CMAKE_DL_LIBS}")
endif()

if(SOLARUS_CODE_COVERAGE)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_libraries(solarus PUBLIC gcov)
    target_compile_options(solarus PUBLIC -fprofile-arcs -ftest-coverage)
  else()
    message(FATAL_ERROR "Code coverage instrumentation is only supported for GNU compilers.")
  endif()
endif()

if(SOLARUS_PROFILING)
  target_link_libraries(solarus PUBLIC easy_profiler)
  target_compile_definitions(solarus PUBLIC BUILD_WITH_EASY_PROFILER=1)
endif()

if(OPENGL_FOUND)
  target_link_libraries(solarus PUBLIC OpenGL::GL)
endif()

if(LUA_FOUND)
  target_link_libraries(solarus PUBLIC Lua::Lua)
elseif(LUAJIT_FOUND)
  target_link_libraries(solarus PUBLIC Lua::LuaJIT)
endif()

if(SOLARUS_GAMECONTROLLERDB_INSTALL)
  install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/gamecontrollerdb.txt"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/solarus"
  )
endif()

if(APPLE)
  include(cmake/macOS/macOSBuild.cmake)

  target_sources(solarus
    PUBLIC
      "${CMAKE_CURRENT_SOURCE_DIR}/include/solarus/core/AppleInterface.h"
    PRIVATE
      "${CMAKE_CURRENT_SOURCE_DIR}/src/core/AppleInterface.mm"
  )
endif()

if(ANDROID)
  target_link_libraries(solarus PUBLIC android log EGL GLESv1_CM GLESv2)
endif()

if(MSVC)
  target_compile_options(solarus PUBLIC /EHsc /w)
endif()

if(GCWZERO)
  target_compile_definitions(solarus PUBLIC GCWZERO)
endif()

if(WIN32)
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/res/libsolarus.rc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/res/libsolarus.rc"
  )
  target_sources(solarus
    PRIVATE
      "${CMAKE_CURRENT_BINARY_DIR}/res/libsolarus.rc"
  )

  target_compile_definitions(solarus
    PUBLIC
      $<$<BOOL:${SOLARUS_LUA_WIN_UNICODE_WORKAROUND}>:SOLARUS_LUA_WIN_UNICODE_WORKAROUND>
  )
endif()
