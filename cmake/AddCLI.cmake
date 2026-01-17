# Ensure option() honors normal variables (CMP0077)
if(POLICY CMP0077)
  cmake_policy(SET CMP0077 NEW)
endif()

# Whether the user wants to build the Solarus CLI (solarus-run).
option(SOLARUS_CLI "Generate the Solarus command-line interface (CLI)" ON)

if(SOLARUS_CLI)
  add_subdirectory(cli)
endif()
