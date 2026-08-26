---
name: solarus-lua-doc-update
description: Use when adding, removing, or changing methods in the Solarus Lua API and the corresponding documentation in doc/docs/lua-api/ needs to be updated. Covers file locations, heading format, parameter/return-value style, and cross-linking conventions.
---

# Updating the Solarus Lua API documentation

## 1. File locations

The documentation lives under `doc/docs/lua-api/`. The directory structure mirrors the API structure:

```
doc/docs/lua-api/
  map-entities/       ← one file per entity type (enemy.md, hero.md, custom-entity.md, …)
  movements/          ← movement types
  drawable-objects/   ← sprites, surfaces, text surfaces
  audio/              ← sounds and music
  controls/           ← input handling
  map.md              ← map-level API
  game.md             ← game/savegame API
  custom-states.md    ← sol.state API
  general-features.md ← sol.main, sol.timer, etc.
  timers.md
  video.md
  shaders.md
  menus.md
  files.md
  language-functions.md
  equipment-items.md
```

Find the right file for the API you changed before writing anything.

## 2. Method heading format

Every public method gets its own `###` heading followed by a blank line:

```markdown
### `entity:method_name(param1[, optional_param])`
```

- Use the Lua receiver (`enemy:`, `map:`, `sol.main.`, etc.) as the prefix.
- Wrap optional parameters in `[brackets]`.
- No trailing period or extra punctuation.

## 3. Section structure

After the heading:

1. **One-sentence description** — what the method does, present tense.
2. *(Optional)* **Context paragraph** — when/why to use it, important caveats, links to related concepts.
3. **Parameters** — definition list, one entry per parameter:
   ```
   `param_name` (type)
   : Description.
   ```
4. **Return value** — definition list entry named `Return value (type)`:
   ```
   Return value (boolean)
   : `true` if ...
   ```
   Omit entirely for `void`/no-return methods.

For parameters and return values, the type in parentheses is the Lua type: `string`, `integer`, `number`, `boolean`, `table`, `function`, or an entity type like `enemy` / `map`. Use `nil` for optional absent values and `string or nil` for methods that return either.

## 4. Placement within the file

Insert new method sections **in the same logical group** as related methods. For example, `enemy:can_traverse_ground()` goes right after `enemy:set_obstacle_behavior()` because they are all about obstacle/ground behaviour. Do not append to the end of the file unless there is no natural group.

Use `grep -n "^### \`"` on the target file to get a quick map of all existing headings and their line numbers before deciding where to insert.

## 5. Version notes

Do **not** mention the quest format version for new methods — readers don't need to know when something was added.

Only add a version note when a change **breaks backward compatibility** (e.g. a method was removed, its signature changed, or its behavior changed in a way that silently breaks existing quests). In that case add a short sentence such as:

```
This method's behavior changed in quest format X.Y: ...
```

## 6. Cross-linking

Use Markdown relative links. Common targets:

- Another method on the same page: `[`entity:other_method()`](#entityother_method)`
  (anchor = heading text lowercased, `:` and `()` removed, spaces → `-`).
- `map:get_ground()`: `[`map:get_ground()`](../map.md#mapget_groundx-y-layer)`
- Ground values: `[ground](../map.md#mapget_groundx-y-layer)`
- Movements: `[move](../movements/index.md)`
- Tiles: `[tiles](./tile.md)` (or `../map-entities/tile.md` from outside the folder)
- Hero: `[hero](./hero.md)` / `[hero](../map-entities/hero.md)`

Link ground-type parameters to `map:get_ground()` — this is where the list of valid ground strings is documented. Always cross-link sibling methods (getter ↔ setter, or method ↔ its behavioral prerequisite).

## 7. Style rules

- **No HTML**, no raw `<br>` tags — use Markdown only.
- Keep descriptions concise: one sentence for the method, one short paragraph for context when needed.
- Use backticks for: method names, parameter names, literal string values (`"flying"`, `"normal"`), Lua keywords (`nil`, `true`, `false`).
- Use `*italics*` sparingly — only for genuinely emphasized terms.
- Bullet lists for enumerated values (obstacle behaviors, ground types, state names). Use 4-space indent inside a definition list item to keep indentation correct:
  ```
  `param` (string)
  : Possible values are:

      - `"value_a"`
      - `"value_b"`
  ```
- Never document defaults inside the parameter description alone — put them in the prose description so they are findable.

## 8. Verifying your changes

The docs use MkDocs. You do not need to build the site to verify structure, but do:

1. **Read the surrounding section** after editing to confirm spacing and heading levels look right.
2. **Check anchor links** you added point to real headings by grepping for them in the target file.
3. **Look at a comparable method** in the same file (e.g. the existing getter when you added a setter) to confirm the style matches.

Do not run a build step — just visual review is sufficient for a doc-only change.

## 9. Quick example

Adding `enemy:can_traverse_ground(ground)` after `enemy:set_obstacle_behavior()`:

```markdown
### `enemy:can_traverse_ground(ground)`

Returns whether this enemy can traverse a kind of ground.

The default value depends on the enemy's [obstacle behavior](#enemyget_obstacle_behavior).
Overrides set with [`enemy:set_can_traverse_ground()`](#enemyset_can_traverse_groundground-traversable)
take priority.

`ground` (string)
: A kind of ground. See [`map:get_ground()`](../map.md#mapget_groundx-y-layer) for the possible values.

Return value (boolean)
: `true` if this enemy can traverse this kind of ground.

### `enemy:set_can_traverse_ground(ground, traversable)`

Sets whether this enemy can traverse a kind of ground, overriding the default
behavior determined by [`enemy:set_obstacle_behavior()`](#enemyset_obstacle_behaviorobstacle_behavior).

`ground` (string)
: A kind of ground. See [`map:get_ground()`](../map.md#mapget_groundx-y-layer) for the possible values.

`traversable` (boolean)
: Whether this enemy can traverse this kind of ground.
```
