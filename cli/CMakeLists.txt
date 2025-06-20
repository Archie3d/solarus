project(cli
  VERSION "${CMAKE_PROJECT_VERSION}"
  DESCRIPTION "Command-line interface (CLI) for Solarus."
  HOMEPAGE_URL "${CMAKE_PROJECT_HOMEPAGE}"
  LANGUAGES CXX
)
if(NOT PROJECT_VERSION_TWEAK)
  set(PROJECT_VERSION_TWEAK 0)
endif()

add_executable(solarus-run "")

target_sources(solarus-run
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp"
)

if(WIN32)
  file(TO_NATIVE_PATH "../images/solarus_icon.ico" ICON_PATH)
  string(REPLACE "\\" "\\\\" ICON_PATH "${ICON_PATH}")
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/solarus-run.rc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/src/solarus-run.rc"
  )
  target_sources(solarus-run
    PRIVATE
      "${CMAKE_CURRENT_BINARY_DIR}/src/solarus-run.rc"
  )
endif()

target_link_libraries(solarus-run
  PUBLIC
    solarus
    SDL2::Main
)

install(TARGETS solarus-run
  RUNTIME DESTINATION "${SOLARUS_EXECUTABLE_INSTALL_DESTINATION}"
)

if(UNIX AND NOT APPLE)
  install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/man/solarus-run.6"
    DESTINATION "${SOLARUS_MANUAL_INSTALL_DESTINATION}/man6"
  )
endif()
