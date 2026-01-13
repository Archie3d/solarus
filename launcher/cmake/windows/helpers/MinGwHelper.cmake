include_guard(GLOBAL)

# CMake functions to resolve UCRT dependencies on Windows (MinGW).
# These are used to deploy required DLLs alongside the application.
# The function get_all_required_libraries_from_exe_ucrt can be used to
# get the list of required DLLs for a given executable, and should be called
# recursively to resolve all dependencies, during installation.

# Computes a cache key based on the timestamps and sizes of the given binaries.
# Arguments:
#  OUT_KEY: Output variable to store the computed cache key (MD5 hash).
#  ARGN: List of binary paths to consider.
function(mingw_compute_cache_key OUT_KEY)
  set(SEGMENTS "")
  foreach(BINARY IN LISTS ARGN)
    if(EXISTS "${BINARY}")
      file(TIMESTAMP "${BINARY}" TS UTC)
      file(SIZE "${BINARY}" SZ)
      list(APPEND SEGMENTS "${BINARY}:${TS}:${SZ}")
    endif()
  endforeach()

  string(JOIN "|" KEY_DATA ${SEGMENTS})
  string(MD5 KEY "${KEY_DATA}")

  set(${OUT_KEY} "${KEY}" PARENT_SCOPE)
endfunction()

# Detects the MinGW runtime based on the C compiler path.
# Arguments:
#  OUT_RUNTIME: Output variable to store the detected runtime ("UCRT", "CLANG", "MINGW").
# If detection fails, a fatal error is raised.
function(mingw_detect_runtime OUT_RUNTIME)
  # Get the MinGW runtime from the environment, otherwise detect it for MSYS2.
  if(DEFINED ENV{MINGW_RUNTIME})
    set(MINGW_RUNTIME "$ENV{MINGW_RUNTIME}")
    return()
  endif()

  # MSYS2: Prefer C compiler path, fallback to C++ compiler or MSYSTEM env.
  set(COMPILER_PATH "${CMAKE_C_COMPILER}")
  if(NOT COMPILER_PATH AND CMAKE_CXX_COMPILER)
    set(COMPILER_PATH "${CMAKE_CXX_COMPILER}")
  endif()
  # Normalize path and make case-insensitive comparisons.
  string(REPLACE "\\" "/" COMPILER_PATH "${COMPILER_PATH}")
  string(TOLOWER "${COMPILER_PATH}" COMPILER_PATH_LC)

  # Method 1: Check MSYS2-specific path patterns (Windows).
  if(COMPILER_PATH_LC MATCHES "/ucrt64/")
    set(${OUT_RUNTIME} "UCRT" PARENT_SCOPE)
    return()
  elseif(COMPILER_PATH_LC MATCHES "/clang64/")
    set(${OUT_RUNTIME} "CLANG" PARENT_SCOPE)
    return()
  elseif(COMPILER_PATH_LC MATCHES "/mingw64/" OR COMPILER_PATH_LC MATCHES "/mingw32/")
    set(${OUT_RUNTIME} "MINGW" PARENT_SCOPE)
    return()
  endif()

  # Method 2: Check MSYSTEM environment variable (MSYS2 on Windows).
  if(DEFINED ENV{MSYSTEM})
    string(TOUPPER "$ENV{MSYSTEM}" _MSYS)
    if(_MSYS STREQUAL "UCRT64")
      set(${OUT_RUNTIME} "UCRT" PARENT_SCOPE)
      return()
    elseif(_MSYS STREQUAL "CLANG64")
      set(${OUT_RUNTIME} "CLANG" PARENT_SCOPE)
      return()
    elseif(_MSYS STREQUAL "MINGW64" OR _MSYS STREQUAL "MINGW32")
      set(${OUT_RUNTIME} "MINGW" PARENT_SCOPE)
      return()
    endif()
  endif()

  message(FATAL_ERROR "Unable to detect MinGW runtime (compiler='${CMAKE_C_COMPILER}', MSYSTEM='$ENV{MSYSTEM}')")
endfunction()

# List of UCRT DLLs that should not be copied.
set(MINGW_IGNORED_UCRT_DLLS
  ucrtbase
)

# List of core Windows core DLLs that should not be copied.
set(MINGW_IGNORED_WINDOWS_DLLS
  advapi32
  authz
  avrt
  comdlg32
  d3d11
  d3d12
  dnsapi
  dxgi
  dwmapi
  dwrite
  gdi32
  imm32
  iphlpapi
  kernel32
  kernelbase
  mpr
  msctf
  netapi32
  ntdll
  ole32
  oleaut32
  rpcrt4
  secur32
  setupapi
  shell32
  shlwapi
  user32
  userenv
  usp10
  uxtheme
  version
  winhttp
  winmm
  ws2_32
)

# Tells whether a DLL is part of MinGW or Windows core DLLs.
# Arguments:
#  DLL_NAME: Name of the DLL (without .dll extension).
function(mingw_is_api_ms_win_dll DLL_NAME RESULT)
  string(TOLOWER "${DLL_NAME}" DLL_LOWERCASE)
  if(DLL_LOWERCASE MATCHES "^(api-ms-win-|ext-ms-win-)")
    set(${RESULT} TRUE PARENT_SCOPE)
  else()
    set(${RESULT} FALSE PARENT_SCOPE)
  endif()
endfunction()

# Tells whether a DLL should be ignored (not copied) because it is part of UCRT
# or Windows core DLLs. Qt DLLs are also ignored, because they are handled by
# the Qt deployment tool.
# Arguments:
#  DLL_NAME: Name of the DLL (without .dll extension).
function(mingw_is_ignored_dll DLL_NAME RESULT)
  # Normalize to lowercase base name without extension for comparisons.
  string(TOLOWER "${DLL_NAME}" DLL_LOWERCASE)
  string(REGEX REPLACE "\\.[dD][lL][lL]$" "" DLL_BASENAME "${DLL_LOWERCASE}")

  # Windows core
  list(FIND MINGW_IGNORED_WINDOWS_DLLS "${DLL_BASENAME}" POS)
  if(NOT POS EQUAL -1)
    unset(POS)
    set(${RESULT} TRUE PARENT_SCOPE)
    return()
  endif()

  # UCRT runtime (only relevant for UCRT/CLANG environments)
  if(NOT MINGW_RUNTIME)
    mingw_detect_runtime(MINGW_RUNTIME)
  endif()
  if(MINGW_RUNTIME STREQUAL "UCRT" OR MINGW_RUNTIME STREQUAL "CLANG")
    list(FIND MINGW_IGNORED_UCRT_DLLS "${DLL_BASENAME}" POS)
    if(NOT POS EQUAL -1)
      unset(POS)
      set(${RESULT} TRUE PARENT_SCOPE)
      return()
    endif()
  endif()

  # api-ms-win-* and ext-ms-win-* shims
  mingw_is_api_ms_win_dll("${DLL_BASENAME}" IS_API_MS_WIN)
  if(IS_API_MS_WIN)
    unset(IS_API_MS_WIN)
    set(${RESULT} TRUE PARENT_SCOPE)
    return()
  endif()

  set(${RESULT} FALSE PARENT_SCOPE)
endfunction()

# Tells whether a DLL path is located in a system directory (Windows).
# Arguments:
#  DLL_PATH: Full path to the DLL.
#  RESULT: Output variable to store the result (TRUE/FALSE).
function(mingw_is_dll_in_system_path DLL_PATH RESULT)
  string(REPLACE "\\" "/" DLL_PATH_NORM "${DLL_PATH}")
  string(TOLOWER "${DLL_PATH_NORM}" DLL_PATH_LC)
  if(DLL_PATH_LC MATCHES "/windows/" OR DLL_PATH_LC MATCHES ":/windows/")
    set(${RESULT} TRUE PARENT_SCOPE)
  else()
    set(${RESULT} FALSE PARENT_SCOPE)
  endif()
endfunction()

# Extracts the list of DLL names required by a binary.
# Arguments:
#  BINARY_PATH: Path to the binary to scan (executable or DLL).
#  OUT_VAR: Output variable to store the list of DLL names (lowercase, with .dll extension).
function(mingw_get_dll_names_from_binary BINARY_PATH OUT_VAR)
  if(NOT OBJDUMP_EXECUTABLE)
    find_program(OBJDUMP_EXECUTABLE NAMES objdump REQUIRED)
  endif()

  execute_process(
    COMMAND "${OBJDUMP_EXECUTABLE}" -p "${BINARY_PATH}"
    OUTPUT_VARIABLE OBJDUMP_OUTPUT
    RESULT_VARIABLE OBJDUMP_RESULT
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )

  if(NOT OBJDUMP_RESULT EQUAL 0)
    set(${OUT_VAR} "" PARENT_SCOPE)
    return()
  endif()

  string(REGEX MATCHALL "DLL Name: ([^\r\n]+)" OUTPUT_LINES "${OBJDUMP_OUTPUT}")

  set(DLLS "")
  foreach(OUTPUT_LINE IN LISTS OUTPUT_LINES)
    string(REGEX REPLACE "DLL Name: " "" DLL "${OUTPUT_LINE}")
    list(APPEND DLLS "${DLL}")
  endforeach()

  list(REMOVE_DUPLICATES DLLS)
  set(${OUT_VAR} "${DLLS}" PARENT_SCOPE)
endfunction()

# Recursively resolves all UCRT dependencies of an executable.
# Keyword args:
#   OUT_VAR    <var>            : Output variable name to receive resolved DLL paths (required).
#   BINARY_DIR <dir>            : Base binary directory used for caching and relative EXTRA_DIRS (required).
#   EXTRA_DIRS <dir1;dir2;...>  : Additional directories to search for DLLs.
#   BINARIES   <bin1;bin2;...>  : Explicit list of binaries to resolve (required).
function(mingw_resolve_runtime_deps)
  cmake_parse_arguments(LOCAL "" "OUT_VAR;BINARY_DIR" "EXTRA_DIRS;BINARIES" ${ARGN})
  get_filename_component(CXX_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
  get_filename_component(CXX_PREFIX "${CXX_DIR}" DIRECTORY)

  message("Resolving MinGW runtime dependencies...")

  # Ensure runtime is detected for cache key construction.
  if(NOT MINGW_RUNTIME)
    mingw_detect_runtime(MINGW_RUNTIME)
  endif()

  # Prepare cache directory.
  if(NOT LOCAL_OUT_VAR)
    message(FATAL_ERROR "OUT_VAR is required")
  endif()
  if(NOT LOCAL_BINARY_DIR)
    message(FATAL_ERROR "BINARY_DIR is required")
  endif()
  set(BINARY_DIR "${LOCAL_BINARY_DIR}")

  set(CACHE_DIR "${BINARY_DIR}/mingw/cache/deps/${MINGW_RUNTIME}")
  file(MAKE_DIRECTORY "${CACHE_DIR}")

  # Initialize data structures.
  set(QUEUE "")
  set(RESOLVED_PATHS "")

  # Require explicit BINARIES argument.
  set(BINARIES ${LOCAL_BINARIES})
  if(NOT BINARIES)
    message(FATAL_ERROR "BINARIES is required")
  endif()
  message(VERBOSE "Binaries to process: ${BINARIES}")
  foreach(BINARY IN LISTS BINARIES)
    if(EXISTS "${BINARY}")
      list(APPEND QUEUE "${BINARY}")
    else()
      message(FATAL_ERROR "Executable not found: ${BINARY}")
    endif()
  endforeach()

  # Get the cache key.
  mingw_compute_cache_key(CACHE_KEY ${QUEUE})
  set(CACHE_FILE "${CACHE_DIR}/${CACHE_KEY}.txt")

  # If cache exists, use it and return early.
  if(EXISTS "${CACHE_FILE}")
    # Convert lines to a CMake list (with ;).
    file(READ "${CACHE_FILE}" CACHE_CONTENT)
    string(REGEX REPLACE "\r?\n" ";" CACHED_DEPS "${CACHE_CONTENT}")
    # Remove potential trailing empty entry.
    list(REMOVE_ITEM CACHED_DEPS "")
    set(${LOCAL_OUT_VAR} "${CACHED_DEPS}" PARENT_SCOPE)
    message("Done resolving, using cache.")
    message(VERBOSE "Cache file: ${CACHE_FILE}")
    return()
  else()
    message(VERBOSE "No cached MinGW runtime dependencies found, resolving...")
  endif()

  # Prepare extra search directories (optional): collected from keyword
  # argument EXTRA_DIRS.
  set(EXTRA_DIRS "")
  foreach(EXTRA_DIR IN LISTS LOCAL_EXTRA_DIRS)
    if(NOT IS_ABSOLUTE "${EXTRA_DIR}")
      list(APPEND EXTRA_DIRS "${BINARY_DIR}/${EXTRA_DIR}")
    else()
      list(APPEND EXTRA_DIRS "${EXTRA_DIR}")
    endif()
  endforeach()

  # Process the queue.
  while(QUEUE)
    # Get required DLLs for the current binary already lowercase and normalized).
    list(POP_FRONT QUEUE CURRENT_BINARY)
    mingw_get_dll_names_from_binary("${CURRENT_BINARY}" DLLS)

    # Process each required DLL.
    foreach(DLL IN LISTS DLLS)
      message(VERBOSE "Processing: ${DLL}")

      # Ignore Windows core and shim DLLs.
      set(IGNORED FALSE)
      mingw_is_ignored_dll("${DLL}" IGNORED)
      if(IGNORED)
        message(VERBOSE "  Skipping ignored: ${DLL}")
      endif()

      # Check if already visited.
      set(VISITED TRUE)
      if(NOT IGNORED)
        string(REGEX REPLACE "[^A-Za-z0-9_]" "_" DLL_KEY "${DLL}")
        if(VISITED_${DLL_KEY})
          message(VERBOSE "  Skipping visited: ${DLL}")
          set(VISITED TRUE)
        else()
          set(VISITED_${DLL_KEY} TRUE)
          set(VISITED FALSE)
        endif()
      endif()

      # Only process if not ignored and not visited.
      if(NOT IGNORED AND NOT VISITED)
        message(VERBOSE "  Searching: ${DLL}")
        # Important: clear cache entry to avoid stale results between iterations.
        unset(DLL_PATH CACHE)

        find_file(
          DLL_PATH
          NAMES "${DLL}" "lib${DLL}" "lib_${DLL}"
          PATHS
            "$ENV{MINGW_PREFIX}"
            "${CXX_PREFIX}"
            "${BINARY_DIR}"
            "${CMAKE_BINARY_DIR}"
            "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
            "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}"
            "${CMAKE_INSTALL_PREFIX}"
            ${EXTRA_DIRS}
          PATH_SUFFIXES
            bin
            .
          HINTS "${CXX_DIR}"
          REQUIRED
        )

        if(DLL_PATH)
          message(VERBOSE "    Found: ${DLL_PATH}")
          # Guard against accidentally picking up Windows system directories.
          mingw_is_dll_in_system_path("${DLL_PATH}" IS_SYSTEM_PATH)
          if(IS_SYSTEM_PATH)
            message(VERBOSE "      Skipping system path: ${DLL_PATH}")
          else()
            message(VERBOSE "      Resolved: ${DLL_PATH}")
            list(APPEND RESOLVED_PATHS "${DLL_PATH}")
            list(APPEND QUEUE "${DLL_PATH}")
          endif()
        else()
          message(FATAL_ERROR "Could not find ${DLL}")
        endif()
      endif()
    endforeach()
  endwhile()

  # Remove duplicates from resolved paths.
  list(REMOVE_DUPLICATES RESOLVED_PATHS)

  # Persist results to cache for subsequent runs.
  if(RESOLVED_PATHS)
    string(JOIN "\n" CACHE_LINES ${RESOLVED_PATHS})
    file(WRITE "${CACHE_FILE}" "${CACHE_LINES}\n")
    message("Cached MinGW runtime dependencies: ${CACHE_FILE}")
  else()
    file(WRITE "${CACHE_FILE}" "")
    message("Cached empty MinGW runtime dependencies: ${CACHE_FILE}")
  endif()

  set(${LOCAL_OUT_VAR} "${RESOLVED_PATHS}" PARENT_SCOPE)
  message("Done resolving.")
endfunction()

# Generates a CMake script to deploy MinGW runtime dependencies.
# Typically, this script is installed and run during installation.
# Keyword arguments:
#  TARGET: Target name whose dependencies to resolve (required).
#  BIN_DIR: Relative install directory for runtime DLLs (required).
#  OUTPUT_SCRIPT: Variable name to set with the generated script path (required).
# Usage:
#   mingw_generate_deploy_script(
#     TARGET        my_executable
#     BIN_DIR       "."
#     OUTPUT_SCRIPT MINGW_DEPLOY_SCRIPT
#     EXTRA_DIRS    engine plugins)
function(mingw_generate_deploy_script)
  cmake_parse_arguments(MINGW "" "TARGET;BIN_DIR;OUTPUT_SCRIPT" "EXTRA_DIRS" ${ARGN})
  if(NOT MINGW_TARGET)
    message(FATAL_ERROR "mingw_generate_deploy_script: TARGET is required")
  endif()
  if(NOT MINGW_BIN_DIR)
    message(FATAL_ERROR "mingw_generate_deploy_script: BIN_DIR is required")
  endif()
  if(NOT MINGW_OUTPUT_SCRIPT)
    message(FATAL_ERROR "mingw_generate_deploy_script: OUTPUT_SCRIPT (variable name) is required")
  endif()

  # Compute unique output path in the build tree (timestamp + random suffix)
  # to avoid stale caching and mirror qt_generate_deploy_script behavior.
  string(RANDOM LENGTH 6 ALPHABET 0123456789abcdef MINGW_RAND)
  string(REPLACE "-" "_" NORMALIZED_TARGET "${MINGW_TARGET}")
  string(TOLOWER "${NORMALIZED_TARGET}" NORMALIZED_TARGET)
  set(MINGW_SCRIPT_PATH "${CMAKE_CURRENT_BINARY_DIR}/mingw/deploy_${NORMALIZED_TARGET}_${MINGW_RAND}.cmake")

  # Remove all previous scripts if any.
  file(GLOB OLD_SCRIPTS
    "${CMAKE_CURRENT_BINARY_DIR}/mingw/deploy_${NORMALIZED_TARGET}_*.cmake"
  )
  foreach(OLD_SCRIPT IN LISTS OLD_SCRIPTS)
    file(REMOVE "${OLD_SCRIPT}")
  endforeach()

  # Prepare template with @-vars and generator expressions.
  set(MINGW_TARGET "${MINGW_TARGET}")
  set(MINGW_BIN_DIR "${MINGW_BIN_DIR}")
  if(MINGW_EXTRA_DIRS)
    # Preserve list formatting; embed directly into the generated script.
    set(MINGW_EXTRA_DIRS_STR "${MINGW_EXTRA_DIRS}")
  else()
    set(MINGW_EXTRA_DIRS_STR "")
  endif()
  string(CONFIGURE [=[
# Resolve and install MinGW dependencies for the target executable.
include("@CMAKE_CURRENT_SOURCE_DIR@/cmake/windows/helpers/MinGwHelper.cmake")

# At the moment when this script is run, CMAKE_CURRENT_BINARY_DIR may not be defined,
# so we set a fixed variable to point to the binary directory of this script.
set(MINGW_DEPLOY_BINARY_DIR "@CMAKE_CURRENT_BINARY_DIR@")

mingw_resolve_runtime_deps(
  OUT_VAR    RUNTIME_DEPENDENCIES
  BINARY_DIR ${MINGW_DEPLOY_BINARY_DIR}
  EXTRA_DIRS @MINGW_EXTRA_DIRS_STR@
  BINARIES   "$<TARGET_FILE:@MINGW_TARGET@>"
)

message("Installing MinGW runtime dependencies...")
message(VERBOSE "Destination: ${CMAKE_INSTALL_PREFIX}/@MINGW_BIN_DIR@")

foreach(DLL IN LISTS RUNTIME_DEPENDENCIES)
  message(VERBOSE "Installing: ${DLL}")
  file(INSTALL "${DLL}"
    DESTINATION "${CMAKE_INSTALL_PREFIX}/@MINGW_BIN_DIR@"
    TYPE FILE
    FOLLOW_SYMLINK_CHAIN
  )
endforeach()

if(DEFINED ENV{MINGW_EXTRA_DLLS})
  # An extra lists of dependencies can be optionally provided as well.
  # Syntax: SOURCE_PATH,RENAME;SOURCE_PATH,RENAME,...
  set(MINGW_EXTRA_DLLS "$ENV{MINGW_EXTRA_DLLS}")

  message("Installing extra MinGW runtime dependencies...")
  foreach(DLL IN LISTS MINGW_EXTRA_DLLS)
    string(REPLACE "," ";" DLL_PARTS "${DLL}")
    list(GET DLL_PARTS 0 DLL)
    list(GET DLL_PARTS 1 DLL_RENAME)
    message(VERBOSE "Installing: ${DLL} (rename to: ${DLL_RENAME})")
    file(INSTALL "${DLL}"
      DESTINATION "${CMAKE_INSTALL_PREFIX}/@MINGW_BIN_DIR@"
      TYPE FILE
      RENAME "${DLL_RENAME}"
      FOLLOW_SYMLINK_CHAIN
    )
  endforeach()
endif()

message("Done installing MinGW runtime dependencies.")
]=]
    MINGW_SCRIPT_CONTENT
    @ONLY)

  file(GENERATE OUTPUT "${MINGW_SCRIPT_PATH}" CONTENT "${MINGW_SCRIPT_CONTENT}")
  # Return the path via the named output variable.
  set(${MINGW_OUTPUT_SCRIPT} "${MINGW_SCRIPT_PATH}" PARENT_SCOPE)
endfunction()
