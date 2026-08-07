---
name: entity-lua-api-split-migration
description: Use when splitting an entity type's Lua API out of EntityApi.cpp into its own file under src/lua/entity/. Covers file structure, method signatures, what to move, what stays in EntityApi.cpp, and how to wire up CMake and LuaContext.h. The Camera entity was done first as the pilot — follow the same pattern exactly.
---

# Migrating an entity Lua API to its own file

`EntityApi.cpp` is being progressively split so that each entity type lives
in `src/lua/entity/{EntityType}Api.cpp`. The Camera entity was the first to
be migrated; use it as the reference implementation.

## File locations

| What | Where |
|---|---|
| New implementation | `src/lua/entity/{PascalCase}Api.cpp` |
| Existing monolith | `src/lua/EntityApi.cpp` |
| Header with declarations | `include/solarus/lua/LuaContext.h` |
| CMake source list | `cmake/SolarusLibrarySources.cmake` |

Example: `Camera` → `src/lua/entity/CameraApi.cpp`.

## What goes into the new file

Move **all** of the following from `EntityApi.cpp`:

1. `LuaContext::is_{type}(lua_State*, int)` — userdata type-check helper
2. `LuaContext::check_{type}(lua_State*, int)` — checked cast helper
3. `LuaContext::push_{type}(lua_State*, {Type}&)` — push-to-stack helper
4. Every `LuaContext::{type}_api_{name}(lua_State*)` implementation function
5. A new `LuaContext::register_{type}_entity(const std::vector<luaL_Reg>& common_methods, const std::vector<luaL_Reg>& metamethods)` method — contains the `{type}_methods` vector and the `register_type(...)` call that were previously inside `register_entity_module()`

Do **not** create a separate header file for the new `.cpp`. All declarations
stay in `LuaContext.h` where they already are.

## Includes in the new file

The new file needs only:

```cpp
#include "solarus/core/CurrentQuest.h"   // if version-gated methods exist
#include "solarus/core/Game.h"            // if the entity interacts with Game
#include "solarus/entities/EntityTypeInfo.h"
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"
```

`LuaContext.h` already includes `<lua.hpp>`, `Camera.h` (and therefore
`CameraPtr.h`, `Scale.h`, `FRectangle.h`, `Transition.h`), so you generally
don't need to add those explicitly. Add only what the entity's own methods
actually use that isn't transitively available through `LuaContext.h`.

Add a `#include "solarus/entities/{EntityType}.h"` for the entity class
itself if it is not already pulled in by `LuaContext.h`.

## New registrar method signature

```cpp
// In LuaContext.h (private section, alongside register_entity_module):
void register_{type}_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
);

// In src/lua/entity/{Type}Api.cpp:
void LuaContext::register_{type}_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  std::vector<luaL_Reg> {type}_methods = { ... };
  // version-gated inserts, if any
  {type}_methods.insert({type}_methods.end(), common_methods.begin(), common_methods.end());
  register_type(
      get_entity_internal_type_name(EntityType::{TYPENAME}),
      {},
      {type}_methods,
      metamethods
  );
}
```

The `common_methods` and `metamethods` vectors are built in
`register_entity_module()` in `EntityApi.cpp` and passed down to each
per-type registrar. Do not rebuild or copy them — always receive them as
parameters.

## Changes to EntityApi.cpp

Inside `register_entity_module()`, replace the full Camera-style block:

```cpp
// Before — inline in register_entity_module()
std::vector<luaL_Reg> camera_methods = { ... };
// ...version gates...
camera_methods.insert(..., common_methods...);
register_type(get_entity_internal_type_name(EntityType::CAMERA), {}, camera_methods, metamethods);
```

with a single call:

```cpp
// After
register_camera_entity(common_methods, metamethods);
```

Also delete the moved implementation functions
(`is_camera`, `check_camera`, `push_camera`, all `camera_api_*` bodies)
from `EntityApi.cpp`.

Do **not** remove the `camera_api_*` forward declarations from `LuaContext.h`
— they are `static` method declarations of `LuaContext` itself, not
standalone functions, and they must stay in the header.

## Changes to LuaContext.h

Add the new registrar declaration in the private section next to
`register_entity_module()` (around line 1409):

```cpp
void register_entity_module();
void register_camera_entity(         // already done — use as reference
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
);
void register_{type}_entity(         // new entry for the type you're migrating
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
);
```

## Changes to SolarusLibrarySources.cmake

Add one line immediately after the `EntityApi.cpp` entry (keep them
grouped):

```cmake
"${CMAKE_CURRENT_SOURCE_DIR}/src/lua/EntityApi.cpp"
"${CMAKE_CURRENT_SOURCE_DIR}/src/lua/entity/CameraApi.cpp"   # already present
"${CMAKE_CURRENT_SOURCE_DIR}/src/lua/entity/{Type}Api.cpp"   # add this
```

## Namespace and structure of the new file

The file should look like this skeleton:

```cpp
/*
 * Copyright (C) 2006-2019 Christopho, Solarus - http://www.solarus-games.org
 * ... (same GPL header as all other files)
 */
#include "solarus/core/CurrentQuest.h"
// ... other includes ...
#include "solarus/lua/LuaContext.h"
#include "solarus/lua/LuaTools.h"

namespace Solarus {

bool LuaContext::is_{type}(lua_State* l, int index) { ... }
std::shared_ptr<{Type}> LuaContext::check_{type}(lua_State* l, int index) { ... }
void LuaContext::push_{type}(lua_State* l, {Type}& {type}) { ... }

// All {type}_api_* implementations ...

void LuaContext::register_{type}_entity(
    const std::vector<luaL_Reg>& common_methods,
    const std::vector<luaL_Reg>& metamethods
) {
  // methods vector + version gates + register_type call
}

}  // namespace Solarus
```

No anonymous namespace needed — all functions are `LuaContext` static methods.

## Verification

After the migration:

```bash
# Re-run cmake so the new source is picked up, then build
cmake <build-dir>
cmake --build <build-dir> --target solarus
```

The build must succeed with no new errors or warnings. Compile the new
object file in isolation to confirm:

```bash
ninja -C <build-dir> CMakeFiles/solarus.dir/src/lua/entity/{Type}Api.cpp.o
```

## Entities already migrated

- **Camera** — `src/lua/entity/CameraApi.cpp` ✓

## Entities not yet migrated (rough priority order)

Rough ordering by size and standalone-ness (smallest/cleanest first makes
good early candidates; Hero and Enemy are large and have many cross-cutting
helpers, so leave them for later):

1. Destination
2. Jumper
3. Separator / Sensor (trivial — no custom methods, but worth grouping)
4. Teletransporter
5. NPC
6. Switch
7. Stream
8. Door
9. Stairs
10. Block
11. Chest
12. Pickable
13. Destructible
14. CarriedObject
15. DynamicTile
16. ShopTreasure
17. Camera ✓ (done)
18. Enemy
19. Hero (largest — do last)
20. CustomEntity
