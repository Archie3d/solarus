cmake_minimum_required(VERSION 3.16)
project(solarus-ubuntu-touch LANGUAGES C CXX)

set(SOLARUS_CLI ON CACHE BOOL "")
set(SOLARUS_TESTS OFF CACHE BOOL "")
set(SOLARUS_GL_ES ON CACHE BOOL "")
set(SOLARUS_USE_LUAJIT OFF CACHE BOOL "")
set(SOLARUS_EXECUTABLE_INSTALL_DESTINATION bin CACHE PATH "")
set(CMAKE_INSTALL_LIBDIR "lib/$ENV{ARCH_TRIPLET}" CACHE PATH "")
set(CMAKE_SKIP_INSTALL_RPATH ON)

add_subdirectory(../.. solarus)

set(APP_NAME "Signal Room")
set(APP_ID "signal-room.solarus-games")
set(APP_VERSION "0.1.5")
set(QUEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/quest" CACHE PATH
    "Quest directory containing data/")

configure_file(manifest.json.in manifest.json)
configure_file(solarus.apparmor.in solarus.apparmor)
configure_file(solarus.desktop.in solarus.desktop @ONLY)
add_executable(launch-solarus launch.cpp)
target_compile_features(launch-solarus PRIVATE cxx_std_17)
target_compile_definitions(launch-solarus PRIVATE SOLARUS_CLICK_APP_ID="${APP_ID}")

find_program(SOX_EXECUTABLE sox REQUIRED)
set(SIGNAL_SOUND "${CMAKE_CURRENT_BINARY_DIR}/signal.ogg")
add_custom_command(
  OUTPUT "${SIGNAL_SOUND}"
  COMMAND "${SOX_EXECUTABLE}" -n -r 22050 -c 1 "${SIGNAL_SOUND}"
          synth 0.22 sine 740 fade 0.02 0.22 0.16 gain -12
  VERBATIM
)
add_custom_target(signal_sound ALL DEPENDS "${SIGNAL_SOUND}")

install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/manifest.json"
  "${CMAKE_CURRENT_BINARY_DIR}/solarus.apparmor"
  "${CMAKE_CURRENT_BINARY_DIR}/solarus.desktop"
  icon.svg
  DESTINATION .
)
install(TARGETS launch-solarus RUNTIME DESTINATION .)
install(DIRECTORY "${QUEST_DIR}/data" DESTINATION quest)
install(FILES "${SIGNAL_SOUND}" DESTINATION quest/data/sounds)
install(FILES /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf
  DESTINATION quest/data/fonts
)
install(FILES /usr/share/doc/fonts-dejavu-core/copyright
  DESTINATION licenses RENAME DejaVuSans.txt
)
install(FILES ../../license DESTINATION licenses RENAME Solarus-GPL-3.0.txt)
install(FILES ../../assets/gamecontrollerdb.txt DESTINATION bin)
