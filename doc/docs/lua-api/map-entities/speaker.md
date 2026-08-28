# Speaker

A speaker is an invisible entity that plays a sound. The volume is at its maximum within `inner_radius` pixels of the [camera](./camera.md), silent beyond `outer_radius` pixels, and fades linearly in between. The sound is also panned to the left or right depending on the speaker's horizontal position relative to the camera. This is a simplified 2D approximation of spatial audio.

This type of [map entity](./index.md) can be declared in the [map data file](../../files-specs/map-data-file.md#speaker). It can also be created dynamically with [`map:create_speaker()`](../map.md#mapcreate_speakerproperties).

## Overview

While the map is running, the engine continuously computes the distance and horizontal offset between the speaker and the nearest [camera](./camera.md), and adjusts the volume and panning of the currently playing sound accordingly every frame.

A speaker automatically starts playing its sound when the map starts (if enabled and a sound is set), and stops it when disabled or removed from the map. Scripts can also control playback manually with [`speaker:start()`](#speakerstart), [`speaker:stop()`](#speakerstop) and [`speaker:set_paused()`](#speakerset_pausedpaused).

## Methods Inherited from `entity`

Speakers are particular [map entities](./index.md). Therefore, they inherit all methods from the type map entity.

See [entity](./index.md#methods-of-all-entity-types) to know these methods.

## Methods of the type `speaker`

### `speaker:get_sound()`

Returns the sound played by this speaker.

Return value (string)
: Id of the sound, or `nil` if none is set.

### `speaker:set_sound(sound_id)`

Sets the sound played by this speaker.

If a sound is currently playing, it is replaced by the new one immediately, preserving the paused state.

`sound_id` (string)
: Id of the sound to play.

### `speaker:get_inner_radius()`

Returns the distance from the camera below which the sound is at full volume.

Return value (number)
: The inner radius, in pixels.

### `speaker:set_inner_radius(radius)`

Sets the distance from the camera below which the sound is at full volume.

`radius` (number)
: The new inner radius, in pixels.

### `speaker:get_outer_radius()`

Returns the distance from the camera beyond which the sound is silent.

Return value (number)
: The outer radius, in pixels.

### `speaker:set_outer_radius(radius)`

Sets the distance from the camera beyond which the sound is silent.

`radius` (number)
: The new outer radius, in pixels.

### `speaker:get_gain()`

Returns the extra volume multiplier applied to this speaker's sound, on top of the distance-based volume.

Return value (number)
: The gain, between `0.0` and `1.0`.

### `speaker:set_gain(gain)`

Sets the extra volume multiplier applied to this speaker's sound, on top of the distance-based volume. This can be used to attenuate the volume of a speaker that would otherwise be too loud.

`gain` (number)
: The new gain, between `0.0` and `1.0`.

### `speaker:start()`

Starts or resumes playing this speaker's sound.

Does nothing if the sound is already playing, resumes it if it was paused, or starts it from the beginning otherwise. Does nothing if no sound is set.

### `speaker:stop()`

Stops playing this speaker's sound if any.

### `speaker:set_paused(paused)`

Pauses or resumes this speaker's sound.

`paused` (boolean)
: `true` to pause it, `false` to resume it.

## Events Inherited from `entity`

Events are callback methods automatically called by the engine if you define them.

Speakers are particular [map entities](./index.md). Therefore, they inherit all events from the type map entity.

See [entity](./index.md#events-of-all-entity-types) to know these events.

## Events of the type `speaker`

The following events are specific to speakers.

### `speaker:on_playback_finished(sound_id)`

Called when this speaker's sound finishes playing on its own (reaches its end without being looped).

This event is not called when the sound is stopped manually with [`speaker:stop()`](#speakerstop).

`sound_id` (string)
: Id of the sound that finished playing.
