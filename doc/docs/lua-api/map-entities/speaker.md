# Speaker

A speaker is an invisible entity that plays a sound. The volume is at its maximum within `inner_radius` pixels of the [camera](./camera.md), silent beyond `outer_radius` pixels, and fades linearly in between. The sound is also panned to the left or right depending on the speaker's horizontal position relative to the camera. This is a simplified 2D approximation of spatial audio.

This type of [map entity](./index.md) can be declared in the [map data file](../../files-specs/map-data-file.md#speaker).

## Overview

A speaker is configured entirely through its map properties (`sound_id`, `looped`, `inner_radius` and `outer_radius`): it has no methods or events of its own.

While the map is running, the engine continuously computes the distance and horizontal offset between the speaker and the nearest [camera](./camera.md), and adjusts the sound's volume and panning accordingly every frame.

## Methods Inherited from `entity`

Speakers are particular [map entities](./index.md). Therefore, they inherit all methods from the type map entity.

See [entity](./index.md#methods-of-all-entity-types) to know these methods.

## Methods of the type `speaker`

None.

## Events Inherited from `entity`

Events are callback methods automatically called by the engine if you define them.

Speakers are particular [map entities](./index.md). Therefore, they inherit all events from the type map entity.

See [entity](./index.md#events-of-all-entity-types) to know these events.

## Events of the type `speaker`

None.
