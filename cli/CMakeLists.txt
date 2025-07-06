message(STATUS "Building command-line interface (CLI)")

set(SOLARUS_RUN_DESCRIPTION "Command-line interface (CLI) for Solarus.")

add_executable(solarus-run)

target_sources(solarus-run
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp"
)

target_link_libraries(solarus-run
  PUBLIC
    solarus
    SDL2::SDL2main
)

install(TARGETS solarus-run
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

if(WIN32)
  set_target_properties(solarus-run PROPERTIES WIN32_EXECUTABLE TRUE)

  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/res/solarus-run.rc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-run.rc"
  )
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/res/solarus-run.ico"
    "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-run.ico"
    COPYONLY
  )
  set_source_files_properties(
    "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-run.rc"
      PROPERTIES
        OBJECT_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-run.ico"
  )
  target_sources(solarus-run
    PRIVATE
      "${CMAKE_CURRENT_BINARY_DIR}/res/solarus-run.rc"
  )
endif()

if(UNIX AND NOT APPLE)
  install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/man/solarus-run.6"
    DESTINATION "${CMAKE_INSTALL_MANDIR}/man6"
  )
endif()
