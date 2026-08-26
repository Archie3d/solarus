---
name: luabind-api-migration
description: Use when converting a Lua API implementation from raw lua_State*-based LuaContext:: methods (manual argument checking, manual stack pushes, state_boundary_handle wrapping) to the LuaBind style — free static functions with typed C++ signatures bound via LUA_TO_C_BIND. Applies to entity type files under src/lua/entity/ and to common API modules under src/lua/ (e.g. Timer, Audio, Movement, Map). Not about relocating code between files — see entity-lua-api-split-migration for that, separate and usually prior, step.
---

# Migrating a Lua API to the LuaBind style

Solarus is progressively converting Lua API implementations away from the
old pattern — an `int LuaContext::xxx_api_yyy(lua_State* l)` static method
that manually reads arguments off the stack, calls
`state_boundary_handle(l, [&] {...})` itself, and manually pushes return
values — to the `LuaBind` pattern: a plain free `static` function with an
ordinary typed C++ signature, registered with `LUA_TO_C_BIND(name)` instead
of a raw function pointer. `LuaBind` handles argument checking, error
reporting, exception-boundary handling, and return value pushing for you,
generated from the function's C++ signature.

Reference implementations to read for worked examples: `CameraApi.cpp`
(entity type), `TimerApi.cpp`, `AudioApi.cpp`, `MovementApi.cpp` (modules).
`ChestApi.cpp` is the most up-to-date for the canonical file structure
(methods + events namespaces — see below).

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

## Canonical file structure

Every entity API file should follow this layout:

```
// is_X / check_X / push_X  (LuaContext helpers — stay as LuaContext members)

// Methods:

namespace methods {

static ... method_name(EntityType& e, ...) { ... }
// ...

} // namespace methods

// Events:

namespace events {

static bool on_something(LuaContext& ctx, EntityType& e, ...) { ... }
// ...

} // namespace events

void LuaContext::register_X_entity(...) {
  { "method_name", LUA_TO_C_BIND(methods::method_name) },
  // ...
  { "on_something", C_TO_LUA_BIND(events::on_something) },
  // ...
}
```

The `namespace methods` and `namespace events` wrappers serve two purposes:
- They make the file's structure immediately legible.
- They prevent name-lookup collisions when a function name matches a
  `LuaContext` member (e.g. `on_opened` clashes with the private
  `LuaContext::on_opened` helpers — without the namespace qualifier the
  registration macro, used inside a `LuaContext::register_*` member
  function, would resolve to the class member instead of the free function).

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
namespace methods {

static void set_zoom(Camera& camera, double zx, double zy) {
  camera.set_zoom(Scale(zx, zy));
}

} // namespace methods
```

registered as `{ "set_zoom", LUA_TO_C_BIND(methods::set_zoom) }`.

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
5. **Place it in `namespace methods`** (or `namespace events` for C→Lua
   event handlers) as a `static` function — no anonymous namespace, no
   class member.
6. **Update the registration entry**: `{ "set_zoom", camera_api_set_zoom }`
   → `{ "set_zoom", LUA_TO_C_BIND(methods::set_zoom) }`. This applies
   inside whichever `register_type(...)` / `register_functions(...)` call
   already registers this API — don't restructure that call otherwise.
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
| anything pushed by hand, or a variable count | `LuaBind::OnStack` — see below |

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

## Entity events (C→Lua direction)

Methods go Lua→C (player calls a method, C++ runs). Events go C→Lua (engine
fires an event, Lua script responds). The infrastructure for entity-type-specific
events with typed C++ arguments is separate from `LUA_TO_C_BIND` and uses its
own parallel pattern.

### Key types and macros

- **`EntityEventReg`** — parallel to `luaL_Reg`: `{ const char* name; EntityEventPlaceholder handler; }`.
- **`EntityEventPlaceholder`** (`void*`) — type-erased storage for any event
  handler function pointer. Uses `void*` rather than a typed pointer to avoid
  `-Wcast-function-type-mismatch` (POSIX guarantees function pointer ↔ `void*`
  round-trips).
- **`C_TO_LUA_BIND(func_name)`** — parallel to `LUA_TO_C_BIND`: stores the
  handler address as an `EntityEventPlaceholder`. Use it in an `EntityEventReg`
  initialiser list exactly as `LUA_TO_C_BIND` is used in a `luaL_Reg` list.
- **`LuaContext::fire_entity_event(EntityType, name, entity, args...)`** — the
  call site in C++ entity code. Looks up the registered handler by type+name,
  casts the stored `void*` back to `bool(*)(LuaContext&, Entity&, Args&...)`,
  and calls it. Returns `false` if the event is not registered (version-gated
  out) or the Lua script does not define it.
- **`LuaContext::call_lua_event(name, self, args...)`** — the dispatch layer
  called *inside* each event handler. Does `userdata_has_field` early-exit →
  `find_method` → push args → `call_function`.
- **`LuaContext::register_entity_events(EntityType, vector<EntityEventReg>)`**
  — called once per entity type at registration time, analogous to
  `register_type`. Populates the internal registry.

### The pattern (using `ChestApi.cpp` as the reference)

**1. Static event handler** — inside `namespace events`, before
`register_*_entity`:

```cpp
// Events:

namespace events {

/**
 * \brief Implementation of chest:on_open_failed().
 */
static bool on_open_failed(LuaContext& ctx, Chest& chest, Hero& hero) {
  return ctx.call_lua_event("on_open_failed", chest, hero);
}

} // namespace events
```

Signature is always `bool(LuaContext&, EntityType&, extra C++ args...)`.
`call_lua_event` forwards the extra args to Lua as additional arguments after
`self`. Always use `namespace events` — some event names (e.g. `on_opened`)
clash with private `LuaContext` helper methods of the same name; the namespace
qualifier in `C_TO_LUA_BIND(events::on_opened)` bypasses class-scope lookup
inside `LuaContext::register_*_entity`.

**2. Registration inside `register_*_entity`** — after `register_type`, with
the same version-gating pattern as methods:

```cpp
std::vector<EntityEventReg> chest_events = {
  { "on_opened", C_TO_LUA_BIND(events::on_opened) },
};

if (CurrentQuest::is_format_at_least({ 2, 2 })) {
  chest_events.insert(chest_events.end(), {
    { "on_open_failed", C_TO_LUA_BIND(events::on_open_failed) },
  });
}

register_entity_events(EntityType::CHEST, chest_events);
```

Events added only under a version guard are silently skipped for older quests:
`fire_entity_event` returns `false` immediately for unregistered names.

**3. Call site in the entity's C++ source** — `LuaBind.h` must be included
(needed for the `fire_entity_event` template definition). Replace any old
`LuaContext::chest_on_open_failed(...)` style call:

```cpp
bool handled = get_lua_context()->fire_entity_event(
    EntityType::CHEST, "on_open_failed", *this, hero);
```

**`run_on_main` is not needed** when the call site is C++ game-update logic
that always runs on the main thread (e.g. a block being pushed by the hero,
a chest being opened). `fire_entity_event` → `call_lua_event` calls
`check_callback_thread()` internally, which asserts `current_l == main_l`.

**`run_on_main` IS needed** when the event can be triggered by a Lua API
call that a script may invoke inside a coroutine. In that case `current_l`
is the coroutine's state, not `main_l`, so calling `fire_entity_event`
directly would hit the assertion. The fix is to wrap it:

```cpp
// In the old-style entity_on_xxx dispatcher (EntityApi.cpp), when
// migrating an event that was previously guarded with run_on_main:
run_on_main([this, &entity, arg](lua_State*) {
  fire_entity_event(entity.get_type(), "on_xxx", entity, arg);
});
```

The canonical example is `camera:on_state_changing` / `camera:on_state_changed`:
`camera:start_tracking()` and `camera:start_manual()` are Lua API calls that
scripts can make inside coroutines, so the state-change event dispatch keeps
`run_on_main`.

### Events with complex argument pushing

When the event's Lua arguments involve conditional nil/value logic (e.g.
`on_opened` pushes item+variant or nil+nil depending on whether the treasure
is empty), `call_lua_event`'s variadic `push_any` path still works — use
`std::optional<std::shared_ptr<T>>` for nullable userdata args:

```cpp
static bool on_opened(LuaContext& ctx, Chest& chest, const Treasure& treasure, Hero& hero) {
  std::optional<std::shared_ptr<EquipmentItem>> item_opt;
  std::optional<int> variant_opt;
  if (!treasure.is_empty()) {
    item_opt = treasure.get_item(hero.get_equipment()).shared_from_this_cast<EquipmentItem>();
    variant_opt = treasure.get_variant();
  }
  std::optional<std::string> savegame_opt;
  if (treasure.is_saved()) {
    savegame_opt = treasure.get_savegame_variable();
  }
  return ctx.call_lua_event("on_opened", chest, item_opt, variant_opt, savegame_opt, hero);
}
```

`push_any<optional<shared_ptr<T>>>` pushes nil when the optional is empty,
and pushes the userdata when it has a value.

### What to remove

- Any `bool LuaContext::entity_on_event_name(Entity& e, ...)` member function
  declaration in `LuaContext.h` and its implementation.
- Corresponding `static FunctionExportedToLua` forward declaration if present.

### Scope note

This infrastructure is for **entity-type-specific events with typed C++
arguments** (e.g. `on_open_failed(hero)` on a chest). Common entity lifecycle
events that take no extra arguments (`on_update`, `on_draw`, `on_created`) are
currently wired through direct `LuaContext::entity_on_*` calls and are not part
of this migration.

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

7. **`push_any<optional<shared_ptr<T>>>` requires a forward declaration.**
   The `shared_ptr` overload of `push_any` is defined after the `optional`
   overload in `LuaBind.inl`. If you instantiate `optional<shared_ptr<T>>`
   before both are defined, the compiler errors with "call to function
   'push_any' that is neither visible in the template definition nor found
   by argument-dependent lookup". This was fixed by adding forward
   declarations of the `shared_ptr` and `T*` overloads before the `optional`
   overload — if you hit a similar error for a new type, add its forward
   declaration in the same place.

## Verification

```bash
cmake --build build --target solarus
```

Must build clean (no new warnings) from the touched files. Then exercise
the relevant `tests/testing_quest` Lua test maps:

```bash
grep -rl "method_name(" tests/testing_quest/data/maps
```

Cross-check against `ctest -N` for the exact `-map=` value and run via the
`solarus-run-tests-msys2` skill (Windows) or directly with
`solarus-test-lua-map` (macOS).

## Rough status (snapshot — grep to confirm before trusting)

Already LuaBind-style (fully or mostly):
- `src/lua/`: `AudioApi.cpp`, `ControlsApi.cpp`, `FileApi.cpp`,
  `JoypadApi.cpp`, `MainApi.cpp`, `MovementApi.cpp`, `MusicApi.cpp`,
  `SoundApi.cpp`, `TimerApi.cpp`, `VideoApi.cpp`
- `src/lua/entity/`: `CameraApi.cpp`, `ChestApi.cpp`

Partially migrated: `GameApi.cpp`, `MapApi.cpp`, `MenuApi.cpp`.

Still fully raw: `DrawableApi.cpp`, `EntityApi.cpp` (the common/shared
entity methods), `InputApi.cpp`, `ItemApi.cpp`, `LanguageApi.cpp`,
`ShaderApi.cpp`, `SpriteApi.cpp`, `StateApi.cpp`, `SurfaceApi.cpp`,
`TextSurfaceApi.cpp`, `src/lua/entity/DestinationApi.cpp`.
