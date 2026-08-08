---
name: solarus-run-tests-msys2
description: Use whenever running `ctest` (or any `solarus-test-*.exe` / test map) on this Windows/MSYS2 machine. Fixes every test failing with exit code 0xc0000135 (STATUS_DLL_NOT_FOUND) by copying libsolarus.dll where ctest's baked-in PATH can actually find it. Covers running the full suite, a single test, or one `lua/<map-id>` test map.
---

# Running the Solarus test suite on Windows/MSYS2 without STATUS_DLL_NOT_FOUND

## Root cause

`tests/cmake/AddTests.cmake`'s `_add_test()` wrapper sets a per-test
`ENVIRONMENT` property on every `add_test(...)` it registers:

```cmake
set_tests_properties(${ARGV0} PROPERTIES
  ENVIRONMENT "PATH=${CMAKE_CURRENT_BINARY_DIR}\\;$ENV{PATH}"
)
```

Two things make this bite on Windows:

1. This `PATH` string is baked in at `cmake` **configure** time and fully
   *replaces* the test process's `PATH` at run time — exporting a better
   `PATH` in your shell before calling `ctest` has no effect.
2. `libsolarus.dll` is built into the top-level `build/` directory, but
   `CMAKE_CURRENT_BINARY_DIR` here is `build/tests` (the test executables
   themselves live one level deeper, in `build/tests/bin/`). So neither the
   baked `PATH` nor the exe's own directory (which Windows always searches
   implicitly) ever contains `libsolarus.dll`, and every test binary fails
   to load it with `0xc0000135`.

`libsolarus-testing.dll` doesn't have this problem — its `solarus-testing`
target's runtime output directory is `build/tests` directly, which *is* on
the baked PATH.

## The fix

Copy `libsolarus.dll` from `build/` into `build/tests/` (the directory that
is already on the baked test `PATH`) before invoking `ctest`. Do this every
time after a rebuild, since it's a plain file copy, not a symlink — a stale
copy would silently run old engine code.

From a Bash/PowerShell tool (not MSYS2), copying the file directly is fine;
only running the actual test binaries needs the MSYS2 ucrt64 environment:

```bash
cp "f:/dev/solarus/engine/solarus/build/libsolarus.dll" \
   "f:/dev/solarus/engine/solarus/build/tests/libsolarus.dll"
```

Then run tests as usual, wrapped in the MSYS2 ucrt64 shell per
[AGENTS.local.md](../../../AGENTS.local.md):

```bash
E:/msys64/msys2_shell.cmd -ucrt64 -defterm -no-start -c "cd /f/dev/solarus/engine/solarus/build && ctest 2>&1"
```

Or combine both steps in one call:

```bash
cp "f:/dev/solarus/engine/solarus/build/libsolarus.dll" "f:/dev/solarus/engine/solarus/build/tests/libsolarus.dll" && \
E:/msys64/msys2_shell.cmd -ucrt64 -defterm -no-start -c "cd /f/dev/solarus/engine/solarus/build && ctest 2>&1"
```

This makes all 253 tests pass (verified 2026-08-08), including every
`lua/<map-id>` test map registered in `tests/cmake/AddTestMaps.cmake`.

## Running a subset

Same fix, just narrow with `-R` (regex on test name) or `-E` (exclude):

```bash
# One specific test map
E:/msys64/msys2_shell.cmd -ucrt64 -defterm -no-start -c "cd /f/dev/solarus/engine/solarus/build && ctest -R 'lua/bugs/1990_spin_attack_ice_ground' -V 2>&1"

# All bug regression maps
E:/msys64/msys2_shell.cmd -ucrt64 -defterm -no-start -c "cd /f/dev/solarus/engine/solarus/build && ctest -R 'lua/bugs/' 2>&1"
```

Remember to redo the `cp` after every `ninja` rebuild that touches
`libsolarus.dll` — stale DLL means you're testing yesterday's code with no
warning that anything is wrong.

## Permanent fix (not applied — out of scope for a workflow skill)

The proper source-level fix is to add `CMAKE_BINARY_DIR` (not just
`CMAKE_CURRENT_BINARY_DIR`) to the `ENVIRONMENT PATH` in `_add_test()` in
`tests/cmake/AddTests.cmake`, e.g.:

```cmake
ENVIRONMENT "PATH=${CMAKE_BINARY_DIR}\\;${CMAKE_CURRENT_BINARY_DIR}\\;$ENV{PATH}"
```

That would make the `cp` step above unnecessary on every machine, not just
this one. Not applied here since it changes checked-in CMake for a
local/Windows-only symptom — raise it with the maintainers if it's worth
fixing upstream.
