set(SOLARUSLAUNCHER_CODESIGN_IDENTITY "4464B2CGYB" CACHE STRING "Codesigning identity (`security find-identity -v -p codesigning`)")
set(SOLARUSLAUNCHER_CODESIGN_ENABLED OFF CACHE BOOL "Enable codesigning")
set(SOLARUSLAUNCHER_NOTARIZE_ENABLED OFF CACHE BOOL "Enable notarization")
set(SOLARUSLAUNCHER_NOTARIZE_PROFILE "notarytool-password" CACHE STRING "Notarization profile (`xcrun notarytool store-credentials --apple-id <YOUR_APPLE_ID_EMAIL> --team-id 4464B2CGYB --password <APP_SPECIFIC_PASSWORD> --name <PROFILE_NAME>`)")
# set(DEPLOY_TOOL_OPTIONS_ARG "-libpath=/opt/homebrew/lib")

install(TARGETS ${PROJECT_NAME}
  BUNDLE DESTINATION . COMPONENT ${PROJECT_NAME}
  LIBRARY DESTINATION $<TARGET_FILE_NAME:${PROJECT_NAME}>.app/Contents/Frameworks COMPONENT ${PROJECT_NAME}
)

find_program(MAC_DEPLOY_QT NAMES macdeployqt)

message(STATUS "Deployment: enabled with ${MAC_DEPLOY_QT}")
if(NOT MAC_DEPLOY_QT)
  message(FATAL_ERROR "macdeployqt not found. Please install Qt and add it to your PATH.")
endif()

# -no-codesign only exists in recent macdeployqt versions (older ones reject it and abort).
execute_process(COMMAND ${MAC_DEPLOY_QT}
  OUTPUT_VARIABLE _MACDEPLOYQT_USAGE
  ERROR_VARIABLE _MACDEPLOYQT_USAGE_ERR
)
if("${_MACDEPLOYQT_USAGE}${_MACDEPLOYQT_USAGE_ERR}" MATCHES "-no-codesign")
  set(SOLARUSLAUNCHER_MACDEPLOYQT_NO_CODESIGN "-no-codesign")
else()
  set(SOLARUSLAUNCHER_MACDEPLOYQT_NO_CODESIGN "")
endif()

get_target_property(SOLARUSLAUNCHER_BUNDLE_BASENAME ${PROJECT_NAME} OUTPUT_NAME)
set(SOLARUSLAUNCHER_BUNDLE_NAME "${SOLARUSLAUNCHER_BUNDLE_BASENAME}.app")

get_filename_component(SOLARUS_LIB_DIR ${SOLARUS_LIBRARY} DIRECTORY)

file(CONFIGURE
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/fixup_bundle.cmake
  @ONLY
  CONTENT
  [=[
include(BundleUtilities)

set(BUNDLE_PATH "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@")
set(BUNDLE_LIB_DIR "${BUNDLE_PATH}/Contents/lib")
# Covers Intel Homebrew (/usr/local) and Apple Silicon (/opt/homebrew).
set(HOMEBREW_LIB_DIRS /usr/local/lib /opt/homebrew/lib)

file(MAKE_DIRECTORY "${BUNDLE_LIB_DIR}")

# Resolve the full symlink chain and copy a library into the bundle's lib dir.
# Using a named destination preserves the soname used by @rpath references
# (e.g. libsharpyuv.0.dylib, not the versioned libsharpyuv.0.1.2.dylib filename).
function(bundle_copy_lib lib_name)
  if(EXISTS "${BUNDLE_LIB_DIR}/${lib_name}")
    return()
  endif()
  foreach(search_dir ${HOMEBREW_LIB_DIRS})
    if(EXISTS "${search_dir}/${lib_name}")
      file(REAL_PATH "${search_dir}/${lib_name}" real_path)
      file(COPY_FILE "${real_path}" "${BUNDLE_LIB_DIR}/${lib_name}")
      file(CHMOD "${BUNDLE_LIB_DIR}/${lib_name}"
        PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
      message(STATUS "Pre-copied ${lib_name} into bundle")
      return()
    endif()
  endforeach()
  message(WARNING "Could not pre-copy ${lib_name}: not found in Homebrew lib dirs")
endfunction()

# --- sdl2-compat + SDL3 ---
# sdl2-compat loads SDL3 via dlopen() at runtime, so macdeployqt won't follow
# that dependency. Copy SDL3 explicitly so the bundle works on machines that
# do not have Homebrew / SDL3 installed.
bundle_copy_lib(libSDL3.dylib)

# --- Qt 6.11 / sdl2_image 2.8.12 / jpeg-xl 0.12 @rpath chains ---
# These libraries use @rpath with LC_RPATH = @loader_path/../lib.  macdeployqt
# evaluates that rpath in the bundle context (Contents/lib), so they must already
# be present there before macdeployqt processes the libraries that reference them.
#
#   libwebpdemux.2 -> @rpath/libwebp.7        (Qt webp plugin, sdl2_image)
#   libwebpdemux.2 -> @rpath/libsharpyuv.0    (Qt webp plugin, sdl2_image)
#   libwebp.7      -> @rpath/libsharpyuv.0
#   libjxl.0.12    -> @rpath/libjxl_cms.0.12  (Qt jxl plugin, sdl2_image)
#   libbrotlidec.1 -> @rpath/libbrotlicommon.1 (transitive via libjxl)
bundle_copy_lib(libwebp.7.dylib)
bundle_copy_lib(libsharpyuv.0.dylib)
bundle_copy_lib(libjxl_cms.0.12.dylib)
bundle_copy_lib(libbrotlicommon.1.dylib)

# --- libsolarus ---
# The installed executable references @rpath/libsolarus.N.dylib but CMake strips
# its build rpaths on install, so macdeployqt can't resolve it. Bundle the library
# and give the executable an rpath to Contents/Frameworks before running macdeployqt.
file(REAL_PATH "@SOLARUS_LIBRARY@" _solarus_real)
execute_process(COMMAND otool -D "${_solarus_real}"
  OUTPUT_VARIABLE _solarus_install_name
  COMMAND_ERROR_IS_FATAL ANY
)
if(NOT _solarus_install_name MATCHES "@rpath/(libsolarus[^\n]*\\.dylib)")
  message(FATAL_ERROR "Cannot determine the install name of ${_solarus_real}")
endif()
set(_solarus_soname "${CMAKE_MATCH_1}")
file(MAKE_DIRECTORY "${BUNDLE_PATH}/Contents/Frameworks")
file(COPY_FILE "${_solarus_real}" "${BUNDLE_PATH}/Contents/Frameworks/${_solarus_soname}")
file(CHMOD "${BUNDLE_PATH}/Contents/Frameworks/${_solarus_soname}"
  PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
file(GLOB _bundle_executables "${BUNDLE_PATH}/Contents/MacOS/*")
foreach(_bundle_executable ${_bundle_executables})
  execute_process(COMMAND otool -l "${_bundle_executable}" OUTPUT_VARIABLE _exe_load_commands)
  if(NOT _exe_load_commands MATCHES "path @executable_path/\\.\\./Frameworks ")
    execute_process(COMMAND install_name_tool
      -add_rpath "@executable_path/../Frameworks" "${_bundle_executable}"
      COMMAND_ERROR_IS_FATAL ANY
    )
  endif()
endforeach()

# Deploy Qt frameworks and plugins.
# -no-codesign (when supported): disable macdeployqt's built-in ad-hoc signing.
# Signing is handled separately in codesign_bundle.cmake to support proper
# identity signing and to avoid failures from unsigned subcomponents (libsolarus).
execute_process(COMMAND @MAC_DEPLOY_QT@ "${BUNDLE_PATH}"
  @SOLARUSLAUNCHER_MACDEPLOYQT_NO_CODESIGN@
  -libpath=/usr/local/lib
  -libpath=/opt/homebrew/lib
)

# macdeployqt places libSDL2-2.0.0.dylib (sdl2-compat) in Contents/Frameworks.
# sdl2-compat loads SDL3 via dlopen("@loader_path/libSDL3.dylib"), where
# @loader_path = the directory of the calling library = Contents/Frameworks.
# We must copy libSDL3.dylib there so the dlopen() succeeds at runtime.
set(_SDL3_FW_DEST "${BUNDLE_PATH}/Contents/Frameworks/libSDL3.dylib")
if(NOT EXISTS "${_SDL3_FW_DEST}")
  foreach(search_dir ${HOMEBREW_LIB_DIRS})
    if(EXISTS "${search_dir}/libSDL3.dylib")
      file(REAL_PATH "${search_dir}/libSDL3.dylib" _sdl3_real)
      file(COPY_FILE "${_sdl3_real}" "${_SDL3_FW_DEST}")
      file(CHMOD "${_SDL3_FW_DEST}"
        PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)
      message(STATUS "Copied libSDL3.dylib into Frameworks/ for sdl2-compat")
      break()
    endif()
  endforeach()
endif()

# Get installed Qt Plugins.
file(GLOB_RECURSE QT_PLUGINS "${BUNDLE_PATH}/Contents/Plugins/*.dylib")

# Fixup the bundle: copies any remaining missing libraries and rewrites install names.
fixup_bundle("${BUNDLE_PATH}"
  "${QT_PLUGINS}"
  "@QT6_INSTALL_PREFIX@/lib;/opt/homebrew/lib;/usr/local/lib;@CMAKE_BINARY_DIR@/_deps/solarus-build;@SOLARUS_LIB_DIR@"
)
]=]
)

install(SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/fixup_bundle.cmake COMPONENT ${PROJECT_NAME})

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
message(STATUS "Executing codesign with @SOLARUSLAUNCHER_CODESIGN_IDENTITY@")

set(BUNDLE_PATH "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@")

# 1. Sign standalone dylibs (Contents/lib, Plugins, and non-framework Frameworks entries).
file(GLOB_RECURSE ALL_DYLIBS
  "${BUNDLE_PATH}/Contents/Frameworks/*.dylib"
  "${BUNDLE_PATH}/Contents/lib/*.dylib"
  "${BUNDLE_PATH}/Contents/Plugins/*.dylib"
)
foreach(DYLIB ${ALL_DYLIBS})
  execute_process(COMMAND xcrun codesign
    --force --options runtime --timestamp
    --sign "@SOLARUSLAUNCHER_CODESIGN_IDENTITY@"
    "${DYLIB}"
    COMMAND_ERROR_IS_FATAL ANY
  )
endforeach()

# 2. Sign Qt framework binaries (no .dylib extension) then the framework bundle.
# macdeployqt copies frameworks as e.g. QtCore.framework/Versions/A/QtCore.
file(GLOB QT_FRAMEWORKS "${BUNDLE_PATH}/Contents/Frameworks/*.framework")
foreach(FRAMEWORK ${QT_FRAMEWORKS})
  get_filename_component(FW_NAME "${FRAMEWORK}" NAME_WE)
  set(FW_BINARY "${FRAMEWORK}/Versions/A/${FW_NAME}")
  if(EXISTS "${FW_BINARY}")
    execute_process(COMMAND xcrun codesign
      --force --options runtime --timestamp
      --sign "@SOLARUSLAUNCHER_CODESIGN_IDENTITY@"
      "${FW_BINARY}"
      COMMAND_ERROR_IS_FATAL ANY
    )
  endif()
  execute_process(COMMAND xcrun codesign
    --force --options runtime --timestamp
    --sign "@SOLARUSLAUNCHER_CODESIGN_IDENTITY@"
    "${FRAMEWORK}"
    COMMAND_ERROR_IS_FATAL ANY
  )
endforeach()

# 3. Sign the app bundle itself (with entitlements for the main executable).
execute_process(COMMAND xcrun codesign
  --force --options runtime --timestamp
  --entitlements "@CMAKE_CURRENT_SOURCE_DIR@/cmake/macOS/Entitlements.plist"
  --sign "@SOLARUSLAUNCHER_CODESIGN_IDENTITY@"
  "${BUNDLE_PATH}"
  COMMAND_ERROR_IS_FATAL ANY
)

# 4. Verify.
execute_process(COMMAND codesign --verify --deep --strict --verbose=4 "${BUNDLE_PATH}"
  COMMAND_ERROR_IS_FATAL ANY
)
]=]
  )
  install(SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/codesign_bundle.cmake COMPONENT ${PROJECT_NAME})

  # Enable the following if you want to notarize the bundle.
  if(SOLARUSLAUNCHER_NOTARIZE_ENABLED)
    file(CONFIGURE
      OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/notarize_bundle.cmake
      @ONLY
      CONTENT
      [=[
message(STATUS "Notarizing the bundle")
set(TMP_ZIP_PATH "/tmp/@SOLARUSLAUNCHER_BUNDLE_NAME@.zip")
execute_process(COMMAND ditto -c -k --keepParent
  "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@"
  "${TMP_ZIP_PATH}"
  COMMAND_ERROR_IS_FATAL ANY
)

execute_process(COMMAND xcrun notarytool submit --wait
  --keychain-profile "@SOLARUSLAUNCHER_NOTARIZE_PROFILE@"
  "${TMP_ZIP_PATH}"
  RESULT_VARIABLE NOTARIZE_RESULT
  COMMAND_ERROR_IS_FATAL ANY
)

if(NOT NOTARIZE_RESULT EQUAL 0)
  message(STATUS "Notarization failed with error code ${NOTARIZE_RESULT}")
  message(FATAL_ERROR "run : xcrun notarytool log --keychain-profile \"@SOLARUSLAUNCHER_NOTARIZE_PROFILE@\" <id>"
    COMMAND_ERROR_IS_FATAL ANY
  )
endif()

execute_process(COMMAND xcrun stapler staple "${CMAKE_INSTALL_PREFIX}/@SOLARUSLAUNCHER_BUNDLE_NAME@"
  COMMAND_ERROR_IS_FATAL ANY
)
]=]
    )
    install(SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/notarize_bundle.cmake COMPONENT ${PROJECT_NAME})
  endif()
endif()
