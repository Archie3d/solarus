# Audio context

An object of type `audio_context` represents a custom [audio context](./index.md#audio-contexts), created with [`sol.audio.create_context()`](./index.md#solaudiocreate_contextname).

Like the built-in contexts of `sol.main`, a [game](../game.md) or a [map](../map.md), a custom audio context can have its own [audio effects](../general-features.md#solmainadd_audio_effecteffect) (reverb, chorus, echo, flanger, low-pass and high-pass filters), and can be passed as the `context` parameter of functions like [`sol.sound.create()`](./sound.md#solsoundcreatecontext-sound_id) or [`sol.music.create()`](./music.md#solmusiccreatecontext-music_id) to route sounds and musics through it.

Up to 4 custom audio contexts can exist at the same time. Call [`audio_context:remove()`](#audio_contextremove) once a custom audio context is no longer needed, to free its slot and let a new one be created.

## Methods of `audio_context`

### `audio_context:get_name()`

Returns the name of this audio context.

Return value (string)
: The name that was passed to [`sol.audio.create_context()`](./index.md#solaudiocreate_contextname) when this context was created.

### `audio_context:add_effect(effect, ...)`

Adds an audio effect to this audio context. Generates a Lua error if this effect is already active on this context, or if this context already has the maximum of 4 simultaneous effects.

This method works exactly like [`sol.main.add_audio_effect()`](../general-features.md#solmainadd_audio_effecteffect): see that page for the list of valid effects and their extra parameters.

### `audio_context:set_effect(effect, ...)`

Changes the parameters of an audio effect already active on this audio context. Does nothing if this effect is not currently active on this context.

This method works exactly like [`sol.main.set_audio_effect()`](../general-features.md#solmainset_audio_effecteffect): see that page for the list of valid effects and their extra parameters.

### `audio_context:remove_effect(effect)`

Removes an audio effect previously added to this audio context with [`audio_context:add_effect()`](#audio_contextadd_effecteffect). Does nothing if this effect was not active.

`effect` (string)
: Name of the audio effect to remove. See [`sol.main.add_audio_effect()`](../general-features.md#solmainadd_audio_effecteffect) for the list of valid values.

### `audio_context:remove_all_effects()`

Removes all audio effects currently active on this audio context.

### `audio_context:remove()`

Removes this audio context, freeing its slot so that a new custom audio context can be created.

Any sound or music currently playing in this context is stopped immediately, and all its audio effects are removed. Calling this method again on an already-removed audio context does nothing. Calling any other method of this type (including [`audio_context:add_effect()`](#audio_contextadd_effecteffect)) or passing it as a `context` parameter after it has been removed generates a Lua error.
