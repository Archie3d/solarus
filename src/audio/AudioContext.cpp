/*
 * Copyright (C) 2006-2026 Metallizer, Solarus - http://www.solarus-games.org
 *
 * Solarus is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Solarus is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "solarus/audio/AudioContext.h"
#include "solarus/core/Debug.h"
#include "solarus/core/Logger.h"
#include "solarus/audio/Music.h"
#include "solarus/audio/Sound.h"

namespace Solarus
{

std::map<AudioContext::Identifier, std::shared_ptr<AudioContext>> AudioContext::audio_contexts;

void AudioContext::initialize() {
  audio_contexts[MAIN] = std::make_shared<AudioContext>(MAIN);
  audio_contexts[GAME] = std::make_shared<AudioContext>(GAME);
  audio_contexts[MAP] = std::make_shared<AudioContext>(MAP);
}

void AudioContext::quit() {
  audio_contexts[MAIN].reset();
  audio_contexts[GAME].reset();
  audio_contexts[MAP].reset();
}

void AudioContext::update_all() {
  audio_contexts[MAIN]->update();
  audio_contexts[GAME]->update();
  audio_contexts[MAP]->update();
}

std::shared_ptr<AudioContext> AudioContext::get_context(const Identifier& identifier) {
  auto it = audio_contexts.find(identifier);
  if (it == audio_contexts.end()) {
    Debug::error("Audio context not found");
  }
  return it->second;
}

AudioContext::AudioContext()
  : identifier(MAIN) {
}

AudioContext::AudioContext(Identifier identifier)
  : identifier(identifier) {
}

void AudioContext::update() {
  update_sounds();
  update_musics();
}

void AudioContext::update_sounds() {
  // update the playing sounds
  std::list<SoundPtr> sounds_to_remove;
  for (const SoundPtr& sound: current_sounds) {
    if (!sound->update_playing()) {
      sounds_to_remove.push_back(sound);
    }
  }

  for (const SoundPtr& sound: sounds_to_remove) {
    current_sounds.remove(sound);
  }
}

void AudioContext::update_musics() {
  // Update current music from sol.audio API
  if (current_common_music != nullptr) {
    bool playing = current_common_music->update_playing();
    if (!playing) {
      // Music is finished.
      ScopedLuaRef callback_ref = current_common_music->get_callback();
      current_common_music->stop();
      current_common_music = nullptr;
      callback_ref.call("music callback");
    }
  }

  // Update current musics from sol.music API
  std::list<MusicPtr> musics_to_remove;
  for (const MusicPtr& music: current_musics) {
    if (!music->update_playing()) {
      musics_to_remove.push_back(music);
    }
  }

  for (const MusicPtr& music: musics_to_remove) {
    current_musics.remove(music);
  }
}

void AudioContext::play_sound(SoundPtr sound) {
  current_sounds.remove(sound);  // To avoid duplicates.
  current_sounds.push_back(sound);
  sound->start();
}

void AudioContext::stop_sound(SoundPtr sound) {
  sound->stop();
  current_sounds.remove(sound);
}

void AudioContext::stop_all_sounds() {
  for (const auto& sound : current_sounds) {
    sound->stop();
  }
}

MusicPtr AudioContext::get_common_music() const {
  return current_common_music;
}

void AudioContext::play_common_music(MusicPtr music) {
  if (current_common_music != nullptr) {
    current_common_music->stop();
  }
  current_common_music = music;
  current_common_music->start();
}

void AudioContext::play_music(MusicPtr music) {
  current_musics.push_back(music);
  music->start();
}

void AudioContext::stop_common_music() {
  current_common_music->stop();
  current_common_music = nullptr;
}

void AudioContext::stop_music(MusicPtr music) {
  music->stop();
  current_musics.remove(music);
}

void AudioContext::stop_all_musics() {
  if (current_common_music != nullptr) {
    current_common_music->stop();
  }
  for (const auto& music : current_musics) {
    music->stop();
  }
}

AudioContext::~AudioContext() {
  stop_all_sounds();
  stop_all_musics();
}

} // namespace Solarus
