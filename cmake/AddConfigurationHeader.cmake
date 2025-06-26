# Generate config.h with useful configuration info.

# Check for mkstemp() and unistd.h include.
# mkstemp() and close() are safer than tmpnam(), but POSIX only.
include(CheckFunctionExists)
include(CheckCXXSymbolExists)
include(CheckIncludeFiles)
check_function_exists(mkstemp HAVE_MKSTEMP_FUNCTION)
check_cxx_symbol_exists(mkstemp cstdlib HAVE_MKSTEMP_SYMBOL)
check_include_files(unistd.h HAVE_UNISTD_H)
if(HAVE_MKSTEMP_FUNCTION AND HAVE_MKSTEMP_SYMBOL AND HAVE_UNISTD_H)
  set(SOLARUS_USE_MKSTEMP 1)
endif()

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/include/solarus/config.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/include/solarus/config.h"
)
