---
name: luabind-api-migration
description: Use when converting a Lua API implementation from raw lua_State*-based LuaContext:: methods (manual argument checking, manual stack pushes, state_boundary_handle wrapping) to the LuaBind style — free static functions with typed C++ signatures bound via LUA_TO_C_BIND. Applies to entity type files under src/lua/entity/ (e.g. CameraApi.cpp was the pilot) and to common API modules under src/lua/ (e.g. Timer, Audio, Movement, Map). Not about relocating code between files — see entity-lua-api-split-migration for that, separate and usually prior, step.
---

# Migrating a Lua API to the LuaBind style

Solarus is progressively converting Lua API implementations away from the
old pattern — an `int LuaContext::xxx_api_yyy(lua_State* l)` static method
that manually reads arguments off the stack, calls
`state_boundary_handle(l, [&] {...})` itself, and manually pushes return
values — to the `LuaBind` pattern: a plain (usually free, file-scope
`static`) function with an ordinary typed C++ signature, registered with
`LUA_TO_C_BIND(name)` instead of a raw function pointer. `LuaBind` handles
argument checking, error reporting, exception-boundary handling, and return
value pushing for you, generated from the function's C++ signature.

`Camera` (`src/lua/entity/CameraApi.cpp`) and `Timer`/`Audio`/`Movement`/
`Map` (etc., under `src/lua/`) are reference implementations — read one
before starting if you want worked examples instead of just this
description.

This skill is purely about *implementation style* within whatever file
already contains the API. If the API is an entity type still living inside
`EntityApi.cpp`, use `entity-lua-api-split-migration` first (or not at all
— LuaBind migration works equally well on a function still inside
`EntityApi.cpp`; splitting the file is an independent, optional step).

## Where LuaBind lives

- `include/solarus/lua/LuaBind.h` — the `LUA_TO_C_BIND(func)` /
  `LUA_TO_C_BIND_AS(type, func)` macros, and the public-facing docs on
  supported argument/return shapes (read the big doc comment there once).
- `include/solarus/lua/LuaBind.inl` — the template machinery
  (`CheckStack<T>`, `push_any`, `wrapper()`, `AdaptC<...>`). You mostly
  don't need to read this except to debug an unexpected compile error (see
  Gotchas below).

## Recognizing what's already migrated vs. not

A function is **not yet migrated** if it looks like this:

```cpp
int LuaContext::camera_api_set_zoom(lua_State* l) {
  return state_boundary_handle(l, [&] {
    Camera& camera = *check_camera(l, 1);
    double zx = LuaTools::check_number(l, 2);
    double zy = LuaTools::check_number(l, 3);
    camera.set_zoom(Scale(zx, zy));
    return 0;
  });
}
```

registered as `{ "set_zoom", camera_api_set_zoom }`.

It's **migrated** once it looks like this:

```cpp
static void set_zoom(Camera& camera, double zx, double zy) {
  camera.set_zoom(Scale(zx, zy));
}
```

registered as `{ "set_zoom", LUA_TO_C_BIND(set_zoom) }`.

Grep a file for `LUA_TO_C_BIND` vs `lua_State\* l)` to gauge how far along
it is; files are commonly in a half-migrated state (e.g. `MapApi.cpp`,
`GameApi.cpp`, `MenuApi.cpp`) — migrate what you're asked to and leave the
rest.

## The conversion recipe, per function

For each raw `..._api_..(lua_State* l)` you're converting:

1. **Read the body** and work out, argument by argument, what it actually
   checks (type, required vs optional, which stack index) and what it
   pushes back.
2. **Pick the new signature** using the type mapping and receiver rules
   below.
3. **Write the new function** — plain logic, no manual `lua_push*`/
   `LuaTools::check_*` calls, no `state_boundary_handle` wrapper — unless
   the function has to stay partially raw (see "When to keep it raw").
4. **Rename**: drop the `{type}_api_`/`{module}_api_` prefix; the exposed
   Lua name (`set_zoom`) is normally enough. Keep a short prefix only when
   several receiver types share the same method name in one file and the
   free functions would otherwise collide (see `MovementApi.cpp`'s
   `path_finding_set_target`, `random_path_set_speed`, etc. — one file,
   several movement subtypes, same conceptual method names).
5. **Make it a plain top-level `static` function** in the `Solarus`
   namespace — no anonymous namespace, no class. This matches every
   migrated file in the codebase.
6. **Update the registration entry**: `{ "set_zoom", camera_api_set_zoom }`
   → `{ "set_zoom", LUA_TO_C_BIND(set_zoom) }`. This applies inside
   whichever `register_type(...)` / `register_functions(...)` call already
   registers this API — don't restructure that call otherwise.
7. **If the old function was a `LuaContext::` static member**, delete its
   forward declaration from the giant
   `static FunctionExportedToLua name1, name2, ...;` block in
   `LuaContext.h` (search for its old name). Leave `is_X`/`check_X`/
   `push_X` helpers alone — those stay `LuaContext::` members regardless of
   migration status.
8. **Build** and fix whatever the compiler flags (see Gotchas — most
   compile errors have a one-line cause).

## Type mapping (arguments)

Given a Lua-facing argument, the equivalent C++ parameter type:

| Lua value | C++ parameter type | Notes |
|---|---|---|
| boolean | `bool` | |
| number | `double`, `int`, or `unsigned int` | |
| string | `std::string` or `const char*` | |
| function | `LuaBind::Callback` | wraps a `ScopedLuaRef`; use where the old code did `LuaTools::check_function` |
| enum with `EnumInfoTraits<E>` | `E` | checked against `EnumInfoTraits<E>::names`, same as `LuaTools::check_enum<E>` |
| required userdata (errors if missing/wrong type/nil) | `T&` where `T` derives `ExportableToLua` | e.g. `Camera&`, `Entity&`, `Sprite&` |
| optional userdata (nil ⇒ null) | `T*` or `std::shared_ptr<T>` | matches old `nullptr`-on-nil patterns |
| optional-of-anything | `std::optional<T>` | nil/none ⇒ `std::nullopt`; wraps any of the above (except the already-nullable pointer/shared_ptr forms) |
| array table | `std::vector<T>` | |
| map-like table | `std::map<K, V>` | |

Any argument that doesn't cleanly map to one of the above — most often a
**union of possible types** (e.g. "a number pair, or an entity" in
`camera:get_position_to_track()`) — cannot be auto-checked; see "When to
keep it raw".

## The receiver / first parameter

The first parameter (or first two) get special treatment instead of being
read from the Lua stack as argument 1:

- `LuaContext&` — gives access to engine internals
  (`get_main_loop()`, `warning_deprecated_removal(...)`, etc.) without
  consuming a stack slot. Use when you need engine state but the rest of
  the arguments are ordinary.
- `lua_State*` — raw stack access, for the parts of a function that must
  stay hand-written (see below). Also doesn't consume a stack slot.
- A plain userdata reference as the very first parameter, e.g.
  `static void set_zoom(Camera& camera, double zx, double zy)` — this
  *does* consume stack slot 1, i.e. it's `self` in `camera:set_zoom(...)`.
  This is the normal shape for a method.
- A pointer-to-member, `&Class::method` — lets you bind an existing method
  directly with no wrapper function at all, e.g.
  `LUA_TO_C_BIND(&Timer::is_with_sound)`. Only works when the method's own
  signature is already exactly the desired Lua signature (no repackaging
  needed).

You can combine `LuaContext&` or `lua_State*` *with* a receiver, in that
order: `static void teleport(LuaContext& context, Camera& camera, ...)`
reads `camera` from stack slot 1 as usual.

## Return value mapping

| Old code | New return type |
|---|---|
| `return 0;` inside `state_boundary_handle` (nothing pushed) | `void` |
| pushes exactly one value | that value's C++ type directly (same table as above, plus raw pointer `T*`/`shared_ptr<T>` for nilable userdata — `push_any` handles the null check for you, no manual `if (x == nullptr) lua_pushnil(l)` needed) |
| pushes N fixed values | `std::tuple<T1, T2, ..., TN>` — each element auto-pushed in order |
* anything pushed by hand, or a variable count | `LuaBind::OnStack` — see below |

## When to keep it (partially) raw

Some functions genuinely can't be expressed as a plain typed signature:

- **Union-typed arguments** — e.g. "accept either a number pair or an
  entity" (`camera:get_position_to_track()`). `CheckStack` has no
  std::variant-like alternative-type support.
- **A leading argument that may or may not be present**, decided by
  inspecting its Lua type at runtime rather than by position (e.g.
  `sol.audio`'s optional leading context argument, or `sol.timer.start()`'s
  optional leading context).
- **Custom error/backtrace formatting** that needs direct stack access.
- **Variable argument counts** in general.

For these, keep a `lua_State*` parameter and hand-roll the tricky part with
`LuaTools::` and `lua_*` calls exactly as before — but you can still type
the parts that *are* regular. Two shapes, both real examples in the
codebase:

```cpp
// Only the trailing/variable part is raw; the receiver is still auto-checked.
static LuaBind::OnStack get_position_to_track(lua_State* l, Camera& camera) {
  Point xy;
  if (lua_isnumber(l, 2)) {
    xy.x = LuaTools::check_int(l, 2);
    xy.y = LuaTools::check_int(l, 3);
  } else if (LuaContext::is_entity(l, 2)) {
    xy = LuaContext::check_entity(l, 2)->get_center_point();
  } else {
    LuaTools::type_error(l, 2, "number or entity");
  }
  const Point& p = camera.get_position_to_track(xy);
  lua_pushinteger(l, p.x);
  lua_pushinteger(l, p.y);
  return { 2 };  // LuaBind::OnStack: 2 values already pushed to l
}

// Everything is raw, same as the old style, just re-homed under LUA_TO_C_BIND.
static void play_music(lua_State* l) {
  auto audio_context = get_context(l, AudioContext::Identifier::MAIN, "play_music");
  const std::string& music_id = LuaTools::opt_string(l, 1, Music::none);
  // ...
}
```

Even a fully raw function like `play_music` above is worth converting: you
drop the `state_boundary_handle` wrapper (see Gotchas — `LUA_TO_C_BIND`
already provides it) and it becomes uniform with the rest of the file. Only
skip conversion entirely if a function is about to be deleted/rewritten
anyway.

**`LuaBind::OnStack`** — a single field, `count`. Return `{n}` after
manually pushing `n` values onto `l` yourself. Requires an explicit
`lua_State*` parameter to do the pushing with.

## Function vs. method registration

Don't change *how* the API is registered — only *what* each entry points
to. Two existing shapes:

- **Pure module, no userdata type** (`sol.audio`, `sol.video`, `sol.main`,
  `sol.input`, `sol.file`, ...): `register_functions(module_name,
  functions)`. Every entry is a plain static function, no receiver.
- **Userdata type** (`Timer`, `Camera`, any entity type, movement
  subtypes, `Sprite`, `Surface`, ...): `register_type(module_name,
  functions, methods, metamethods)`. `methods` entries take the userdata
  as their receiver (first stack slot / first typed parameter); `functions`
  (often empty) are namespace-level static functions on the same table.

## Gotchas learned the hard way (read before you hit them)

1. **`T::module_name` is required for any concrete (non-abstract) userdata
   type used as a receiver.** `CheckStack<T&>`'s fast-path branch is
   compiled (not `if constexpr`-discarded) whenever `T` is not abstract,
   and that branch references `T::module_name`. Abstract types (like the
   `Entity` base class) never need this — the branch is discarded for
   them. If you're binding a concrete type that doesn't already declare
   this (check its header first — `Timer`, `Sprite`, `Surface`,
   `PathFindingMovement`, etc. already have one), add:

   ```cpp
   // static information
   static constexpr const char module_name[] = "sol.whatever";
   ```

   The value **must** exactly match the metatable name already used by
   that type's `register_type(...)` call — for entity types that's
   `get_entity_internal_type_name(EntityType::X)` (e.g. `"sol.camera"`),
   not a made-up name. Getting this wrong doesn't crash — it silently
   makes type-checking for that receiver less precise — so copy the exact
   string from the existing `register_type`/`register_{type}_entity` call,
   don't guess.

   (Aside, informational only, don't "fix" it as a side effect of this
   skill: the fast-path this constant feeds is currently dead code in
   `LuaBind.inl` due to an unrelated pre-existing bug — the real type
   check always happens via the fallback `dynamic_pointer_cast` path
   regardless. The constant is still required to compile.)

2. **Receiver parameters must be non-`const`** — `Camera&`, never
   `const Camera&` — even in a pure getter that never mutates anything.
   `CheckStack<T>`'s `is_convertible_v<T, ExportableToLua&>` test is false
   for a `const T&`, so a const receiver fails to compile (falls through
   to the enum/primitive branches and asserts).

3. **Don't call `state_boundary_handle` yourself anymore.** `LUA_TO_C_BIND`'s
   `wrapper()` already wraps every call in it. A migrated function is just
   plain logic — no manual exception-boundary bracket.

4. **Nilable userdata returns don't need a manual null check.** Return
   `EntityPtr`/`SurfacePtr`/`shared_ptr<T>` (or `T*`) directly; `push_any`
   already pushes `nil` for a null pointer.

5. **To hand back a `shared_ptr` to the receiver itself** (e.g. to store it
   or pass it into another API), use `object.shared_from_this_cast<T>()`
   (from `ExportableToLua`) rather than re-`check_`ing the same stack slot.

6. **Overloaded member functions can't be bound with `&Class::method`
   directly** — the compiler can't pick an overload from a bare
   pointer-to-member in that context. Write a one-line free-function
   wrapper that calls the specific overload instead (this is exactly why
   `camera:get_position_on_screen()` — which overloads with a
   `Scale`-taking sibling — is a wrapper function, not
   `LUA_TO_C_BIND(&Camera::get_position_on_screen)`).

## Verification

```bash
E:/msys64/msys2_shell.cmd -ucrt64 -defterm -no-start -c "cd <build-dir> && ninja 2>&1"
```

Must build clean (no new warnings) from the touched files. Then exercise
the relevant `tests/testing_quest` Lua test maps directly (`ctest` itself
is blocked by a pre-existing DLL-`PATH` issue on this machine — see
project memory / `AGENTS.local.md` for the workaround):

```bash
E:/msys64/msys2_shell.cmd -ucrt64 -defterm -no-start -c \
  "export PATH=/f/dev/solarus/engine/solarus/build:\$PATH && \
   cd /f/dev/solarus/engine/solarus/build/tests && \
   ./bin/solarus-test-lua-map.exe -no-audio -no-video -turbo=yes \
   -map=<relevant/map> F:/dev/solarus/engine/solarus/tests/testing_quest"
```

Find relevant maps with
`grep -rl "method_name(" tests/testing_quest/data/maps` and cross-check
against `ctest -N` for the exact `-map=` value. Exit code 0 and no
assertion/error output means pass.

## Rough status (snapshot, will drift — grep to confirm before trusting)

Already LuaBind-style (fully or mostly): `AudioApi.cpp`, `ControlsApi.cpp`,
`FileApi.cpp`, `JoypadApi.cpp`, `MainApi.cpp`, `MovementApi.cpp`,
`MusicApi.cpp`, `SoundApi.cpp`, `TimerApi.cpp`, `VideoApi.cpp`,
`src/lua/entity/CameraApi.cpp`.

Partially migrated: `GameApi.cpp`, `MapApi.cpp`, `MenuApi.cpp`.

Still fully raw: `DrawableApi.cpp`, `EntityApi.cpp` (the common/shared
entity methods, not yet split per-type), `InputApi.cpp`, `ItemApi.cpp`,
`LanguageApi.cpp`, `ShaderApi.cpp`, `SpriteApi.cpp`, `StateApi.cpp`,
`SurfaceApi.cpp`, `TextSurfaceApi.cpp`, `src/lua/entity/DestinationApi.cpp`.
