set(SOLARUSLAUNCHER_CODESIGN_IDENTITY "4464B2CGYB" CACHE STRING "Codesigning identity (`security find-identity -v -p codesigning`)")
set(SOLARUSLAUNCHER_CODESIGN_ENABLED OFF CACHE BOOL "Enable codesigning")
set(SOLARUSLAUNCHER_NOTARIZE_ENABLED OFF CACHE BOOL "Enable notarization")
set(SOLARUSLAUNCHER_NOTARIZE_PROFILE "notarytool-password" CACHE STRING "Notarization profile (`xcrun notarytool store-credentials --apple-id <YOUR_APPLE_ID_EMAIL> --team-id 4464B2CGYB --password <APP_SPECIFIC_PASSWORD> --name <PROFILE_NAME>`)")
# set(DEPLOY_TOOL_OPTIONS_ARG "-libpath=/opt/homebrew/lib")

install(TARGETS ${PROJECT_NAME}
  BUNDLE DESTINATION . COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME}
  LIBRARY DESTINATION $<TARGET_FILE_NAME:${PROJECT_NAME}>.app/Contents/Frameworks COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME}
)

# Install the solarus library into the bundle's Frameworks directory
if(TARGET solarus)
  install(TARGETS solarus
    LIBRARY DESTINATION $<TARGET_FILE_NAME:${PROJECT_NAME}>.app/Contents/Frameworks COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME}
  )
else()
  message(WARNING "Solarus engine target not found, skipping installation into the macOS bundle.")
endif()

find_program(MAC_DEPLOY_QT NAMES macdeployqt)

message(STATUS "Deployment: enabled with ${MAC_DEPLOY_QT}")
if(NOT MAC_DEPLOY_QT)
  message(FATAL_ERROR "macdeployqt not found. Please install Qt and add it to your PATH.")
endif()

get_target_property(SOLARUSLAUNCHER_BUNDLE_BASENAME ${PROJECT_NAME} OUTPUT_NAME)
set(SOLARUSLAUNCHER_BUNDLE_NAME "${SOLARUSLAUNCHER_BUNDLE_BASENAME}.app")

file(CONFIGURE
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/fixup_bundle.cmake
  @ONLY
  CONTENT
  [=[
include(BundleUtilities)

# Used to generate Qt.conf & copy Qt plugins.
execute_process(COMMAND @MAC_DEPLOY_QT@ "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@")

# Get installed Qt Plugins.
file(GLOB_RECURSE QT_PLUGINS "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@/Contents/Plugins/*.dylib")

# Get all libraries already in the bundle's Frameworks directory.
file(GLOB_RECURSE BUNDLE_LIBS "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@/Contents/Frameworks/*.dylib")

# Fixup the bundle.
fixup_bundle("${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@"
  "${QT_PLUGINS};${BUNDLE_LIBS}"
  "@QT6_INSTALL_PREFIX@/lib;/opt/homebrew/lib;${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@/Contents/Frameworks"
)
]=]
)

install(SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/fixup_bundle.cmake COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME})

# Enable the following if you want to sign the bundle.
if(SOLARUSLAUNCHER_CODESIGN_ENABLED)
  if(SOLARUSLAUNCHER_CODESIGN_IDENTITY STREQUAL "")
    message(FATAL_ERROR "Please set SOLARUSLAUNCHER_CODESIGN_IDENTITY to a valid identity.")
  endif()
  message(STATUS "Codesigning: enabled with identity: ${SOLARUSLAUNCHER_CODESIGN_IDENTITY}")
  file(CONFIGURE
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/codesign_bundle.cmake
    @ONLY
    CONTENT
    [=[
message("Executing codesign with @SOLARUSLAUNCHER_CODESIGN_IDENTITY@")

# Sign all dylibs.
# The --deep option is notused because deprecated.
file(GLOB_RECURSE ALL_DYLIBS
  "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@/Contents/Frameworks/*.dylib"
  "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@/Contents/PlugIns/*.dylib"
)

message("Codesigning dylibs")
foreach(DYLIB ${ALL_DYLIBS})
  execute_process(
    COMMAND xcrun codesign --force --options runtime --timestamp --sign "@SOLARUSLAUNCHER_CODESIGN_IDENTITY@" "${DYLIB}"
    OUTPUT_QUIET
    ERROR_QUIET
  )
endforeach()

# Sign all frameworks.
message("Codesigning frameworks")
file(GLOB FRAMEWORKS "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@/Contents/Frameworks/*.framework")
foreach(FRAMEWORK ${FRAMEWORKS})
  execute_process(
    COMMAND xcrun codesign --force --options runtime --timestamp --sign "@SOLARUSLAUNCHER_CODESIGN_IDENTITY@" "${FRAMEWORK}"
    OUTPUT_QUIET
    ERROR_QUIET
  )
endforeach()

# Finally, sign the main bundle.
# Add entitlements file to allow JIT-based code execution, because we use LuaJIT.
message("Codesigning main bundle")
execute_process(COMMAND xcrun codesign
  --force
  --options runtime
  --timestamp
  --entitlements "@CMAKE_CURRENT_SOURCE_DIR@/cmake/macOS/entitlements.plist"
  --sign "@SOLARUSLAUNCHER_CODESIGN_IDENTITY@"
  "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@"
  COMMAND_ERROR_IS_FATAL ANY
)
message("Done codesign")

message("Verifying codesign")
execute_process(COMMAND codesign --verify --strict --verbose=2 "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@"
  COMMAND_ERROR_IS_FATAL ANY
)
message("Done verifying codesign")

message("Codesigning completed successfully")
]=]
  )
  install(SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/codesign_bundle.cmake COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME})

  # Enable the following if you want to notarize the bundle.
  if(SOLARUSLAUNCHER_NOTARIZE_ENABLED)
    file(CONFIGURE
      OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/notarize_bundle.cmake
      @ONLY
      CONTENT
      [=[
message("Notarizing the bundle")

message("Creating zip archive for notarization")
set(TMP_ZIP_PATH "/tmp/@SOLARUSLAUNCHER_BUNDLE_NAME@.zip")
execute_process(COMMAND ditto -c -k --keepParent
  "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@"
  "${TMP_ZIP_PATH}"
  COMMAND_ERROR_IS_FATAL ANY
)

message("Submitting to Apple notary service")
execute_process(COMMAND xcrun notarytool submit --wait
  --keychain-profile "@SOLARUSLAUNCHER_NOTARIZE_PROFILE@"
  "${TMP_ZIP_PATH}"
  RESULT_VARIABLE NOTARIZE_RESULT
  COMMAND_ERROR_IS_FATAL ANY
)

if(NOT NOTARIZE_RESULT EQUAL 0)
  message("Notarization failed with error code ${NOTARIZE_RESULT}")
  message(FATAL_ERROR "run : xcrun notarytool log --keychain-profile \"@SOLARUSLAUNCHER_NOTARIZE_PROFILE@\" <id>"
    COMMAND_ERROR_IS_FATAL ANY
  )
endif()

message("Stapling the notarization ticket to the app bundle")
execute_process(COMMAND xcrun stapler staple "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@"
  COMMAND_ERROR_IS_FATAL ANY
)

message("Notarization completed successfully")
]=]
    )
    install(SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/notarize_bundle.cmake COMPONENT ${SOLARUSLAUNCHER_COMPONENT_NAME})
  else()
    message(STATUS "Notarization: disabled")
  endif()
else()
  message(STATUS "Codesigning: disabled")
  message(STATUS "Notarization: disabled")
endif()
