# Upgrade Your Quest from Solarus 2.1 to Solarus 2.2

The 2.2 version of Solarus is mostly an additive release: it brings a lot of new customization options for the hero, entities, audio and graphics, along with new entity types such as the speaker.
As a result, only a few incompatibilities need your attention when upgrading.

As always, you should make a backup before any upgrade.

In this page, we only focus on the incompatibilities. See the [changelog](https://gitlab.com/solarus-games/solarus/-/blob/master/changelog.md) to know more about the new features.

!!! note "Compatibility layer with 1.5/1.6/2.0/2.1"
    Good news for players!
    Quests in format 1.5, 1.6, 2.0 and 2.1 can still be played by Solarus 2.2 with no modification. Indeed, Solarus 2.2 will detect their old version in `quest.dat` and will keep the old and fully compatible API for them. It is only when you upgrade your quest to 2.2 that your quest gets the new API, and that you need to take care of instructions on this page.

## Upgrading Data Files

Data files other than scripts can be upgraded automatically with Solarus Editor. Open your quest with Solarus Editor 2.2 and a dialog will guide you to upgrade data files.

In addition to the usual format update, the upgrade tool applies the switch renaming described [below](#switch-inactivated-is-now-deactivated) to your map files and sprite files.

## Upgrading Lua Scripts

The Lua scripting API of Solarus 2.2 introduces a small number of incompatibilities.
We give below the list of potential incompatibilities you may have to take care of when upgrading your quest to the Solarus 2.2 format.

### Enemies now play their default animation when restarted

When an enemy is created, hurt, immobilized or otherwise restarted, [`enemy:restart()`](../../lua-api/map-entities/enemy.md) used to always play the animation `"walking"` on its sprites.

In quests with format 2.2, it now plays the **default animation** of each sprite of the enemy instead (the one defined in the sprite's data file).
Quests with an older format keep the previous behavior.

You only have to take action if the default animation of one of your enemy sprites is not `"walking"` and you relied on `"walking"` being played after a restart.
In that case, either change the default animation of the sprite in the sprite editor, or explicitly set the animation in your [`enemy:on_restarted()`](../../lua-api/map-entities/enemy.md) event:

```lua
function enemy:on_restarted()
  enemy:set_animation("walking")
  -- ...
end
```

### Switch: "inactivated" is now "deactivated"

For consistency with `activate()`, `deactivate()` and `on_activated()`, everything named "inactivated" on switches was renamed "deactivated":

| Solarus 2.1 | Solarus 2.2 |
|-------------|-------------|
| `switch:get_inactivate_when_leaving()` | `switch:get_deactivate_when_leaving()` |
| `switch:set_inactivate_when_leaving()` | `switch:set_deactivate_when_leaving()` |
| `switch:on_inactivated()` | `switch:on_deactivated()` |
| `inactivate_when_leaving` property of `map:create_switch()` and of the switch entity in map files | `deactivate_when_leaving` |
| `"inactivated"` animation of switch sprites | `"deactivated"` |

The map files and sprite files are converted automatically by the quest upgrade tool of Solarus Editor.

The old Lua names are still accepted for now, so your scripts keep working, but they are **deprecated** and a warning is printed when they are used.
They will be removed in Solarus 2.4. We recommend you to rename them in your scripts now:

- `switch:get_inactivate_when_leaving()` and `switch:set_inactivate_when_leaving()` are kept as aliases of the new methods.
- `switch:on_inactivated()` is still called if `switch:on_deactivated()` is not defined.
- `map:create_switch()` still accepts the `inactivate_when_leaving` property.
- Switch sprites that only have an `"inactivated"` animation still work.

You can use a search and replace on `inactivat` in your scripts to find all occurrences, then check each one.

More information in the Lua API documentation: [Switch API](../../lua-api/map-entities/switch.md).

### Audio contexts: limit on the number of effects

Solarus 2.2 allows you to create up to 4 additional audio contexts with [`sol.audio.create_context()`](../../lua-api/audio/index.md).

Together with this feature, the number of audio effects that can be applied simultaneously to a given audio context is now limited to 4.
Calling `add_audio_effect()` on a context that already has 4 effects now raises a Lua error. Quests with an older format keep the previous, unlimited behavior.

If your quest stacked more than 4 effects on the same context, remove some of them or spread them over several audio contexts.

More information in the Lua API documentation: [Audio contexts](../../lua-api/audio/audio-context.md).

### `sol.game.delete()` raises an error on failure

[`sol.game.delete()`](../../lua-api/game.md#solgamedeletefile_name) now generates a Lua error if the savegame file exists but could not be deleted, instead of failing silently.

If your quest deletes savegames and the file could be locked or read-only on some platforms, you may want to wrap the call in `pcall()`:

```lua
local success, err = pcall(sol.game.delete, "save1.dat")
if not success then
  print("Could not delete savegame: " .. err)
end
```

## Deprecations

Solarus 2.2 does not remove any function of the Lua API. Some functions deprecated in previous versions (like the old `sol.video` modes functions, `map:move_camera()` or the old `circle_movement` angle functions) still work but print a deprecation warning when used, and are scheduled to be removed in Solarus 2.4.
Take the opportunity of the upgrade to fix the warnings that appear in your logs: each of them tells you which function to use instead.

## Behavior changes that do not require action

The following changes may slightly alter the behavior of your game but should not require any change in your scripts.

- Audio volumes are now real numbers instead of integers, which gives a finer control. Integer values still work.
- Arrow targets and solid switches can now be deactivated again once activated, using the new `switch:set_can_be_deactivated()` method. They are still not deactivated by default.
- Stream entities, blocks, chests, NPCs and destructible objects can be resized, and the origin point of chests, NPCs and destructibles can be customized, from the map editor. Existing entities keep their size and origin.
- The hero's hitbox size and offset can be customized. The default values are unchanged.
- Quests with format 2.2 can use the new entity property types (boolean, number, directions, enemy breed, equipment item, sprite and dialog) for custom entities.
