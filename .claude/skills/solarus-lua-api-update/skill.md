---
name: solarus-lua-api-update
description: Use when adding, modifying, or removing methods in the Solarus Lua API. Covers the full workflow: C++ header declarations, member variables, implementation, LuaBind binding function, registration with version gating, required includes, and build verification. Companion skills — solarus-lua-doc-update for documentation, luabind-api-migration for converting old-style raw bindings, entity-lua-api-split-migration for moving entity APIs to their own files.
---

# Adding or modifying a Solarus Lua API method

This skill covers the end-to-end steps for adding new methods (or modifying existing ones) to the Solarus Lua API. For the documentation side see `solarus-lua-doc-update`. For converting old-style raw bindings to LuaBind style see `luabind-api-migration`.

---

## 1. Locate the relevant files

### Entity types

Each entity type that has been split out lives under `src/lua/entity/{Type}Api.cpp`.
Everything else still lives in `src/lua/EntityApi.cpp`.

The corresponding C++ class is in:
- Header: `include/solarus/entities/{Type}.h`
- Implementation: `src/entities/{Type}.cpp`

### Non-entity modules

| Lua module | C++ API file | C++ class/header |
|---|---|---|
| `sol.audio` / `sol.music` | `src/lua/AudioApi.cpp` | `src/core/Music.h` |
| `sol.main` | `src/lua/MainApi.cpp` | `src/core/MainLoop.h` |
| `sol.timer` | `src/lua/TimerApi.cpp` | `src/core/Timer.h` |
| `map:*` | `src/lua/MapApi.cpp` | `src/core/Map.h` |
| `game:*` | `src/lua/GameApi.cpp` | `src/core/Game.h` |
| custom state | `src/lua/StateApi.cpp` | `src/hero/CustomState.h` |
| movement types | `src/lua/MovementApi.cpp` | `src/movements/` |

---

## 2. Add C++ declarations (header)

Open the entity or module header and add:

1. **Method declarations** in the `public` section, near logically related methods:
   ```cpp
   bool can_traverse_ground(Ground ground) const;
   void set_can_traverse_ground(Ground ground, bool traversable);
   ```

2. **Member variable** in the `private` section if state needs to be stored:
   ```cpp
   std::map<Ground, bool> traversable_grounds;
   ```

3. **Add `#include`** for any type used by the new declarations that isn't already pulled in. For `Ground`, add `#include "solarus/entities/Ground.h"`. Check existing includes before adding — do not duplicate.

---

## 3. Implement the C++ methods

In the `.cpp` implementation file, add the method bodies near related methods (group getter + setter together, keep them close to the member variable they access).

Follow the coding style of surrounding methods — no comments unless the WHY is non-obvious, no error handling for impossible inputs.

---

## 4. Write the LuaBind binding function

In the `*Api.cpp` file, add a **free `static` function** (not a `LuaContext::` method) with a typed C++ signature. Place it near related binding functions.

```cpp
/**
 * \brief Implementation of enemy:can_traverse_ground().
 */
static bool can_traverse_ground(Enemy& enemy, Ground ground) {
  return enemy.can_traverse_ground(ground);
}

/**
 * \brief Implementation of enemy:set_can_traverse_ground().
 */
static void set_can_traverse_ground(Enemy& enemy, Ground ground, bool traversable) {
  enemy.set_can_traverse_ground(ground, traversable);
}
```

**Naming:** Use a short descriptive name.

**Signature rules** — the first parameter is the receiver (stack slot 1):
- Entity/object: `Enemy&`, `Map&`, etc. — never `const T&`
- Enum type `E` with `EnumInfoTraits<E>`: just use `E` directly — LuaBind converts the Lua string automatically using the enum's name table
- Optional parameter: `std::optional<T>` — `nil` or absent becomes `std::nullopt`
- Return `void` for no-return, the C++ type directly for a single return value
- See `luabind-api-migration` for the full type mapping table

**When to keep it partially raw:** If arguments can be union types (e.g. "a number or an entity") or the argument count is variable, add a `lua_State*` as the first parameter and use `LuaTools::` for the tricky parts. See `luabind-api-migration` § "When to keep it raw".

---

## 5. Add the required include for enum types

If the binding function uses a Solarus enum (e.g. `Ground`), its `EnumInfoTraits` specialisation must be visible. The traits are declared in `GroundInfo.h`, not `Ground.h`. The same pattern applies to other enums:

| Enum | Include needed in `*Api.cpp` |
|---|---|
| `Ground` | `#include "solarus/entities/GroundInfo.h"` |
| `EnemyAttack` | `#include "solarus/entities/EnemyAttack.h"` |
| `CollisionMode` | `#include "solarus/entities/CollisionMode.h"` |

The entity's own header (`Enemy.h`) only needs the type's `Ground.h`; the `GroundInfo.h` include belongs in the `*Api.cpp` file that uses LuaBind to convert the string.

---

## 6. Register the method

Find the `std::vector<luaL_Reg> {type}_methods` table in the `register_*` function and add an entry:

```cpp
{ "can_traverse_ground", LUA_TO_C_BIND(can_traverse_ground) },
{ "set_can_traverse_ground", LUA_TO_C_BIND(set_can_traverse_ground) },
```

### Version gating

If the methods should only be available in quests targeting a specific format, wrap the entries in a versioned block instead of adding them to the main table:

```cpp
if (CurrentQuest::is_format_at_least({ 2, 2 })) {
  {type}_methods.insert({type}_methods.end(), {
    { "can_traverse_ground", LUA_TO_C_BIND(can_traverse_ground) },
    { "set_can_traverse_ground", LUA_TO_C_BIND(set_can_traverse_ground) },
  });
}
```

You should base this on the current version defined in CMakeLists.txt.

Place the version block **after** the main methods table and any prior version blocks, but **before** the `{type}_methods.insert(..., common_methods...)` call that appends the shared entity methods.

Existing version blocks in `EnemyApi.cpp` for reference:
- `{ 1, 6 }` — `get_dying_sprite_id`, `set_dying_sprite_id`, `is_immobilized`, collision mode getters/setters
- `{ 2, 0 }` — savegame variable, sound setters/getters
- `{ 2, 2 }` — `can_traverse_ground`, `set_can_traverse_ground` (added by this feature)

---

## 7. Build and verify

```bash
cmake --build build --target solarus 2>&1 | tail -20
```

The build must be clean — no new errors, no new warnings. If the binding function is registered but the function definition is not found by the linker, check for a typo in `LUA_TO_C_BIND(name)` — the name must exactly match the static function's name.

Then run any relevant test maps (see `solarus-test-map` for how to run a single map):

```bash
./build/tests/bin/solarus-test-lua-map -no-audio -no-video -turbo=yes \
  "-map=features/1978_enemy_can_traverse_ground" tests/testing_quest
```

Exit code 0 and `Simulation finished` in the output means pass.

---

## 8. Checklist

- [ ] Header: declarations added, `#include` for new types added
- [ ] Header: member variable added (if new state is needed)
- [ ] `.cpp`: methods implemented
- [ ] `*Api.cpp`: `#include "...Info.h"` added for any enum used in binding
- [ ] `*Api.cpp`: static binding function(s) added
- [ ] `*Api.cpp`: registration entries added (version-gated if needed)
- [ ] Build clean
- [ ] Test map passes (or new test map written — see `solarus-test-map`)
- [ ] Documentation updated — see `solarus-lua-doc-update`
