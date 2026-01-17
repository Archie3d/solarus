set(CPACK_GENERATOR "ZIP;NSIS")

# Put files under a top-level directory inside the archive.
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)

# Use a distinct file name for the portable archive (ZIP).
set(CPACK_ARCHIVE_FILE_NAME "${CPACK_PACKAGE_FILE_NAME}-portable")

# NSIS forbids '-' in variable names. Sanitize for Windows/NSIS to avoid
# invalid variable names like "solarus-launcher_selected" in the generated
# NSIS script.
string(REGEX REPLACE "[^A-Za-z0-9_\.]" "_" CPACK_PACKAGE_NAME "${CPACK_PACKAGE_NAME}")

set(CPACK_PACKAGE_VENDOR "${SOLARUSLAUNCHER_ORGANISATION}")
set(CPACK_NSIS_DISPLAY_NAME "${SOLARUSLAUNCHER_DISPLAY_NAME}")
set(CPACK_NSIS_INSTALLER_NAME "${SOLARUSLAUNCHER_DISPLAY_NAME} Installer")
set(CPACK_NSIS_PACKAGE_NAME "${SOLARUSLAUNCHER_DISPLAY_NAME}")
set(CPACK_NSIS_EXECUTABLES_DIRECTORY ".")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Installer for ${SOLARUSLAUNCHER_DISPLAY_NAME}")
set(CPACK_THREADS "0") # Use all available CPU cores for compression.

set(CPACK_NSIS_INSTALLED_ICON_NAME "${SOLARUSLAUNCHER_EXECUTABLE_NAME}.exe")
set(CPACK_PACKAGE_EXECUTABLES "${SOLARUSLAUNCHER_EXECUTABLE_NAME};${SOLARUSLAUNCHER_DISPLAY_NAME}")
set(CPACK_NSIS_HELP_LINK "${LINKS_HELP}")
set(CPACK_NSIS_URL_INFO_ABOUT "${PROJECT_HOMEPAGE_URL}")
set(CPACK_NSIS_CONTACT "${LINKS_CONTACT}")

# NSIS MUI needs native windows paths (with backslashes i.e. "\", escaped
# properly so the generated CPackConfig.cmake parses correctly.
file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/cpack/NSIS/NSISInstallerIcon.ico" CPACK_NSIS_MUI_ICON)
string(REPLACE "\\" "\\\\" CPACK_NSIS_MUI_ICON "${CPACK_NSIS_MUI_ICON}")
set(CPACK_NSIS_MUI_UNICON "${CPACK_NSIS_MUI_ICON}")

file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/cpack/NSIS/NSISWelcomeImage.bmp" CPACK_NSIS_MUI_WELCOMEFINISHPAGE_BITMAP)
string(REPLACE "\\" "\\\\" CPACK_NSIS_MUI_WELCOMEFINISHPAGE_BITMAP "${CPACK_NSIS_MUI_WELCOMEFINISHPAGE_BITMAP}")
set(CPACK_NSIS_MUI_UNWELCOMEFINISHPAGE_BITMAP "${CPACK_NSIS_MUI_WELCOMEFINISHPAGE_BITMAP}")

file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/cpack/NSIS/NSISHeaderImage.bmp" CPACK_NSIS_MUI_HEADERIMAGE)
string(REPLACE "\\" "\\\\" CPACK_NSIS_MUI_HEADERIMAGE "${CPACK_NSIS_MUI_HEADERIMAGE}")

set(CPACK_NSIS_COMPRESSOR "/SOLID /FINAL lzma")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_MODIFY_PATH OFF)
set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/cpack/NSIS/NSISLicense.rtf")

# Install under Program Files (x86) for 32-bit, Program Files for 64-bit.
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
	set(_NSIS_PROGRAMFILES "$PROGRAMFILES64")
	set(CPACK_PACKAGE_ARCHITECTURE "x64")
  message(STATUS "CPack NSIS installer architecture: 64-bit.")
else()
	set(_NSIS_PROGRAMFILES "$PROGRAMFILES")
	set(CPACK_PACKAGE_ARCHITECTURE "x86")
  message(STATUS "CPack NSIS installer architecture: 32-bit.")
endif()
set(CPACK_NSIS_INSTALL_ROOT "${_NSIS_PROGRAMFILES}\\\\${SOLARUSLAUNCHER_ORGANISATION}") # Needs four backslashes to escape correctly.

# Set a fixed install directory name without version for the installer.
set(CPACK_PACKAGE_INSTALL_DIRECTORY "${SOLARUSLAUNCHER_DISPLAY_NAME}")
set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "${SOLARUSLAUNCHER_DISPLAY_NAME}")

# Inject version info directly into the generated NSIS script.
set(CPACK_NSIS_INSTALLER_MUI_ICON_CODE "
!define MUI_ICON    \\\"${CPACK_NSIS_MUI_ICON}\\\"
!define MUI_UNICON  \\\"${CPACK_NSIS_MUI_UNICON}\\\"
VIProductVersion ${CPACK_PACKAGE_VERSION}.${PROJECT_VERSION_TWEAK}
VIFileVersion    ${CPACK_PACKAGE_VERSION}.${PROJECT_VERSION_TWEAK}
VIAddVersionKey  \\\"ProductName\\\"      \\\"${CPACK_NSIS_INSTALLER_NAME}\\\"
VIAddVersionKey  \\\"FileDescription\\\"  \\\"${CPACK_PACKAGE_DESCRIPTION_SUMMARY}\\\"
VIAddVersionKey  \\\"CompanyName\\\"      \\\"${CPACK_PACKAGE_VENDOR}\\\"
VIAddVersionKey  \\\"LegalCopyright\\\"   \\\"${SOLARUSLAUNCHER_COPYRIGHT}\\\"
VIAddVersionKey  \\\"LegalTrademarks\\\"  \\\"${SOLARUSLAUNCHER_TRADEMARKS}\\\"
VIAddVersionKey  \\\"FileVersion\\\"      \\\"${CPACK_PACKAGE_VERSION}.${PROJECT_VERSION_TWEAK}\\\"
VIAddVersionKey  \\\"ProductVersion\\\"   \\\"${CPACK_PACKAGE_VERSION}\\\"
VIAddVersionKey  \\\"OriginalFilename\\\" \\\"${CPACK_PACKAGE_FILE_NAME}.exe\\\"
")

# Include a pre-configured NSIS helper to avoid any ${...} in CMake arguments.
set(CPACK_NSIS_INCLUDE_SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/NSISWriteAppSize.nsh")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cpack/NSIS/NSISWriteAppSize.nsh.in"
  ${CPACK_NSIS_INCLUDE_SCRIPT}
  @ONLY
)
file(TO_NATIVE_PATH "${CPACK_NSIS_INCLUDE_SCRIPT}" CPACK_NSIS_INCLUDE_SCRIPT)
string(REPLACE "\\" "\\\\" CPACK_NSIS_INCLUDE_SCRIPT "${CPACK_NSIS_INCLUDE_SCRIPT}")

# Set the file extension for the document type.
set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
  ; Create file association.
  WriteRegStr HKCR \".${SOLARUSLAUNCHER_DOCUMENT_EXTENSION}\" \"\" \"${SOLARUSLAUNCHER_DOCUMENT_IDENTIFIER}\"
  WriteRegStr HKCR \"${SOLARUSLAUNCHER_DOCUMENT_IDENTIFIER}\" \"\" \"${SOLARUSLAUNCHER_DOCUMENT_NAME}\"
  WriteRegStr HKCR \"${SOLARUSLAUNCHER_DOCUMENT_IDENTIFIER}\\DefaultIcon\" \"\" \"$INSTDIR\\${SOLARUSLAUNCHER_EXECUTABLE_NAME}.exe,1\"
  WriteRegStr HKCR \"${SOLARUSLAUNCHER_DOCUMENT_IDENTIFIER}\\shell\\open\\command\" \"\" '\"$INSTDIR\\${SOLARUSLAUNCHER_EXECUTABLE_NAME}.exe\" \"%1\"'
  DetailPrint \"Registry modified: file association added\"

  ; Compute installed size and write to Apps list.
  !include \"${CPACK_NSIS_INCLUDE_SCRIPT}\"
")
string(REPLACE "\\" "\\\\" CPACK_NSIS_EXTRA_INSTALL_COMMANDS "${CPACK_NSIS_EXTRA_INSTALL_COMMANDS}")
string(REPLACE "\"" "\\\"" CPACK_NSIS_EXTRA_INSTALL_COMMANDS "${CPACK_NSIS_EXTRA_INSTALL_COMMANDS}")

set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "
  DeleteRegKey HKCR \".${SOLARUSLAUNCHER_DOCUMENT_EXTENSION}\"
  DeleteRegKey HKCR \"${SOLARUSLAUNCHER_DOCUMENT_IDENTIFIER}\"
  DetailPrint \"Registry modified: file association removed\"
")
string(REPLACE "\\" "\\\\" CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "${CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS}")
string(REPLACE "\"" "\\\"" CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "${CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS}")

# Components.
if(CPACK_GENERATOR MATCHES "NSIS")
  # Enable monolithic install if NSIS is used, to skip the annoying component selection page.
  set(CPACK_MONOLITHIC_INSTALL ON) # The installer will skip the component selection page.
else()
  set(CPACK_MONOLITHIC_INSTALL OFF)
  # Install only the launcher's component from this project.
  # Engine components are controlled via CPACK_INSTALL_CMAKE_PROJECTS
  # below for multi-project packaging.
  set(CPACK_COMPONENTS_ALL ${SOLARUSLAUNCHER_COMPONENT_NAME})
endif()

if(SOLARUSLAUNCHER_BUILD_ENGINE)
  # Limit multi-project install to required components only (runtime-only for engine).
  # Format: <build_dir>;<project_name>;<component>;</install_dir>
  set(CPACK_INSTALL_CMAKE_PROJECTS
    "${CMAKE_BINARY_DIR};solarus-launcher;${SOLARUSLAUNCHER_COMPONENT_NAME};/"
    "${CMAKE_BINARY_DIR}/engine;solarus;solarus_runtime;/"
    "${CMAKE_BINARY_DIR}/engine;solarus;solarus_data;/"
  )
else()
  # Include installed engine data files when using a pre-built engine installation.
  # Note: the trailing slash in the source directory is required to copy the filetree
  # that is inside and not the directory itself into the destination. Do not remove.
  install(DIRECTORY "${SOLARUS_DATA_DIR}/" DESTINATION .)
endif()
