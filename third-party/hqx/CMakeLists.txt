cmake_minimum_required(VERSION 3.12...4.0)

project(hqx LANGUAGES C)

add_library(hqx STATIC)

# Note: 'hqx.c' implements a command-line tool which is not required for Solarus.
# It is not included in the sources below because it requires another third-party library.
target_sources(hqx
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hqx.h"
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/common.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hq2x.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hq3x.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hq4x.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/init.c"
)

target_include_directories(hqx
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|AppleClang|Clang)$")
  target_compile_options(hqx PRIVATE "-w")
endif()

set_target_properties(hqx
  PROPERTIES
    FOLDER "third-party"
    POSITION_INDEPENDENT_CODE ON
)

install(
  FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hqx.h"
  DESTINATION
    "${SOLARUS_HEADERS_INSTALL_DESTINATION}/solarus/third-party"
)

add_library(HQX::HQX ALIAS hqx)
