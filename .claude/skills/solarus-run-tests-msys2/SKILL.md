---
name: solarus-run-tests-msys2
description: Use whenever running `ctest` (or any `solarus-test-*.exe` / test map) on this Windows/MSYS2 machine. Fixes every test failing with exit code 0xc0000135 (STATUS_DLL_NOT_FOUND) by copying libsolarus.dll where ctest's baked-in PATH can actually find it, and every test failing with 0xc0000409 (quest-properties, map-data, sprite-data, tileset-data) by normalizing CRLF-corrupted `.dat` test-quest files back to LF. Covers running the full suite, a single test, or one `lua/<map-id>` test map.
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

## Second failure mode: 0xc0000409 on quest-properties / map-data / sprite-data / tileset-data

These 4 tests round-trip a data file: import a `.dat` file from
`tests/testing_quest/data/`, re-export it in memory, then byte-compare the
export against the raw file content. They crash with `0xc0000409`
(STATUS_STACK_BUFFER_OVERRUN) instead of cleanly reporting a mismatch, but
the real problem shows up in the log
(`build/Testing/Temporary/LastTest.log`) as e.g. `Quest properties: exported
file differs from the original one` even though the two printed blocks look
identical — the actual difference is CRLF vs LF line endings, invisible in
a terminal dump.

**Root cause:** the exporter always writes LF-only. The files themselves
are stored as LF in the git blob (`git show HEAD:<path>` confirms this),
but on this machine roughly 47 of the 371 `.dat` files under
`tests/testing_quest/data/` sit in the *working tree* with CRLF — most
likely reintroduced by something writing them in Windows text mode (e.g.
the Solarus editor GUI resaving a test map) after checkout. Because
`.gitattributes` used to declare `*.dat text` without `eol=lf`, Windows'
`core.eol=native` conversion silently treated the CRLF copy as clean
against the LF blob, so `git status`/`git diff` never flagged it — the
corruption was invisible until a test actually byte-compared the file.

Fixed 2026-08-27: `.gitattributes` now pins `*.dat text eol=lf`, so git
itself will keep these files LF on any future checkout regardless of local
`core.autocrlf`/`core.eol` settings, and — importantly — will now show a
real `git diff` if something reintroduces CRLF, instead of hiding it.

**If this resurfaces** (e.g. after using the Solarus editor GUI on a test
quest file), re-normalize with:

```bash
cd /f/dev/solarus/engine/solarus
find tests/testing_quest/data -iname "*.dat" -exec file {} \; | grep CRLF | cut -d: -f1 | \
  while IFS= read -r f; do sed -i 's/\r$//' "$f"; done
```

Then re-run `git diff --stat -- tests/testing_quest/data` — it should come
back empty (content-identical to the LF blobs), confirming no real content
was lost.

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
