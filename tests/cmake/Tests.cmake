set(TESTING_QUEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/testing_quest")

list(APPEND TEST_SOURCES
  src/tests/Initialization.cpp
  src/tests/QuestProperties.cpp
  src/tests/MapData.cpp
  src/tests/LanguageData.cpp
  src/tests/PathFinding.cpp
  src/tests/PathMovement.cpp
  src/tests/PixelMovement.cpp
  src/tests/Quadtree.cpp
  src/tests/SpriteData.cpp
  src/tests/TilesetData.cpp
  src/tests/ShaderData.cpp
  src/tests/LuaMap.cpp
)

include(cmake/TestMaps.cmake)

# Note: To run the tests, CTest needs to be able to find the Solarus library.
# Therefore, CMAKE_BINARY_DIR must be used in WORKING_DIRECTORY and not CMAKE_CURRENT_BINARY_DIR.
# Test and build target names are generated from the test source file name.
# For example: source=MapData.cpp, name=map-data, target=solarus-test-map-data

foreach(TEST_SOURCE IN LISTS TEST_SOURCES)
  get_filename_component(TEST_NAME "${TEST_SOURCE}" NAME_WE)
  string(REGEX REPLACE "(.)([A-Z][a-z]+)" "\\1-\\2" TEST_NAME "${TEST_NAME}")
  string(TOLOWER "${TEST_NAME}" TEST_NAME)
  set(TEST_TARGET "solarus-test-${TEST_NAME}")

  add_executable("${TEST_TARGET}")

  target_sources("${TEST_TARGET}"
    PRIVATE
      "${CMAKE_CURRENT_SOURCE_DIR}/${TEST_SOURCE}"
  )

  target_link_libraries("${TEST_TARGET}"
    PUBLIC
      solarus-testing
      SDL2::Main
  )

  if(TEST_NAME STREQUAL "lua-map")
    foreach(MAP_ID IN LISTS LUA_TEST_MAPS)
      add_test(
        NAME
          "lua/${MAP_ID}"
        COMMAND
          "${TEST_TARGET}" -no-audio -no-video -turbo=yes "-map=${MAP_ID}" "${TESTING_QUEST_DIR}"
        WORKING_DIRECTORY
          "${CMAKE_BINARY_DIR}"
      )
    endforeach()
    foreach(MAP_ID IN LISTS LUA_TEST_MAPS_NON_FATAL)
      add_test(
        NAME
          "lua/${MAP_ID}"
        COMMAND
          "${TEST_TARGET}" -no-audio -no-video -turbo=yes -fatal-errors=no "-map=${MAP_ID}" "${TESTING_QUEST_DIR}"
        WORKING_DIRECTORY
          "${CMAKE_BINARY_DIR}"
      )
    endforeach()
    foreach(MAP_ID IN LISTS LUA_TEST_MAPS_REQUIRE_WINDOW)
          add_test(
        NAME
          "lua/${MAP_ID}"
        COMMAND
          "${TEST_TARGET}" -no-audio -turbo=yes "-map=${MAP_ID}" "${TESTING_QUEST_DIR}"
        WORKING_DIRECTORY
          "${CMAKE_BINARY_DIR}"
      )
    endforeach()
  else()
    add_test(
      NAME
        "${TEST_NAME}"
      COMMAND
        "${TEST_TARGET}" -no-audio -no-video -turbo=yes "${TESTING_QUEST_DIR}"
      WORKING_DIRECTORY
        "${CMAKE_BINARY_DIR}"
    )
  endif()

  if(SOLARUS_TESTS_INSTALL)
    if(TEST_NAME MATCHES "^(initialization|lua-map)$")
      install(TARGETS "${TEST_TARGET}"
        ARCHIVE DESTINATION "${SOLARUS_LIBRARY_INSTALL_DESTINATION}"
        LIBRARY DESTINATION "${SOLARUS_LIBRARY_INSTALL_DESTINATION}"
        RUNTIME DESTINATION "${SOLARUS_EXECUTABLE_INSTALL_DESTINATION}"
      )
    endif()
  endif()
endforeach()
