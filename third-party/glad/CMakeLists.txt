cmake_minimum_required(VERSION 3.12...4.0)

project(glad LANGUAGES C)

add_library(glad STATIC)

target_sources(glad
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include/glad/glad.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/KHR/khrplatform.h"
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/glad.c"
)

target_include_directories(glad
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|AppleClang|Clang)$")
  target_compile_options(glad PRIVATE "-w")
endif()

set_target_properties(glad
  PROPERTIES
    FOLDER "third-party"
    POSITION_INDEPENDENT_CODE ON
)

install(
  DIRECTORY
    "${CMAKE_CURRENT_SOURCE_DIR}/include/glad"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/KHR"
  DESTINATION
    "${SOLARUS_HEADERS_INSTALL_DESTINATION}/solarus/third-party"
)

add_library(Glad::Glad ALIAS glad)
