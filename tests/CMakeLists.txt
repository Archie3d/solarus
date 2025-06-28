message(STATUS "Building testing suite")

option(SOLARUS_TESTS_INSTALL "Install quest testing tools" OFF)

message(STATUS "Install quest testing tools: ${SOLARUS_TESTS_INSTALL}")

add_library(solarus-testing)

target_sources(solarus-testing
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include/tools/TestEnvironment.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/tools/TestEnvironment.inl"
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/tools/TestEnvironment.cpp"
)

target_link_libraries(solarus-testing
  PUBLIC
    solarus
)

target_include_directories(solarus-testing
  PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:include>"
)

set_target_properties(solarus-testing
  PROPERTIES
    VERSION "${PROJECT_VERSION}"
    SOVERSION "${PROJECT_VERSION_MAJOR}"
)

if(APPLE)
  set_target_properties(solarus-testing
    PROPERTIES
      BUILD_WITH_INSTALL_RPATH TRUE
      BUILD_WITH_INSTALL_NAME_DIR TRUE
  )
endif()

if(SOLARUS_TESTS_INSTALL)
  install(TARGETS solarus-testing
    ARCHIVE DESTINATION "${SOLARUS_LIBRARY_INSTALL_DESTINATION}"
    LIBRARY DESTINATION "${SOLARUS_LIBRARY_INSTALL_DESTINATION}"
    RUNTIME DESTINATION "${SOLARUS_EXECUTABLE_INSTALL_DESTINATION}"
  )
endif()

include(cmake/TestTargets.cmake)
