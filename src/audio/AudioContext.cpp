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

#include "solarus/audio/ALWrapper.h"
#include "solarus/audio/AudioContext.h"
#include "solarus/audio/effects/ChorusAudioEffect.h"
#include "solarus/audio/effects/ReverbAudioEffect.h"
#include "solarus/audio/filters/LowPassAudioFilter.h"
#include "solarus/audio/filters/HighPassAudioFilter.h"
#include "solarus/core/Debug.h"
#include "solarus/core/Logger.h"
#include "solarus/audio/Music.h"
#include "solarus/audio/Sound.h"
#include "solarus/lua/LuaContext.h"
#include <vector>

namespace Solarus
{

std::map<AudioContext::Identifier, std::shared_ptr<AudioContext>> AudioContext::audio_contexts;

/**
 * \brief Initializes and create all contexts.
 */
void AudioContext::initialize() {
  audio_contexts[MAIN] = std::make_shared<AudioContext>(MAIN, "main");
  audio_contexts[GAME] = std::make_shared<AudioContext>(GAME, "game");
  audio_contexts[MAP] = std::make_shared<AudioContext>(MAP, "map");
}

/**
 * \brief Destroys all contexts, including custom ones.
 */
void AudioContext::quit() {
  audio_contexts.clear();
}

/**
 * \brief Returns whether the audio contexts are initialized.
 * \return \c true if the audio contexts are initialized.
 */
bool AudioContext::is_initialized() {
  return !audio_contexts.empty() && audio_contexts[MAIN] != nullptr;
}

/**
 * \brief Updates all contexts, including custom ones.
 */
void AudioContext::update_all() {
  for (const auto& kvp : audio_contexts) {
    kvp.second->update();
  }
}

/**
 * \brief Get a specific context with its identifier.
 * \param identifier The context identifier.
 * \return The context object.
 */
std::shared_ptr<AudioContext> AudioContext::get_context(const Identifier& identifier) {
  auto it = audio_contexts.find(identifier);
  if (it == audio_contexts.end()) {
    Debug::error("Audio context not found");
    return nullptr;
  }
  return it->second;
}

/**
 * \brief Creates a new custom audio context.
 *
 * The caller is responsible for checking custom_context_name_taken() and
 * custom_context_limit_reached() beforehand to report a precise error:
 * this method just refuses silently (returning nullptr) if the name is
 * invalid, already taken, or if there is no free custom slot left.
 *
 * \param name The name of the new context. Must be non-empty and different
 * from "main", "game", "map" and from any other currently alive context.
 * \return The new context, or nullptr if it could not be created.
 */
std::shared_ptr<AudioContext> AudioContext::create_custom_context(const std::string& name) {

  if (name.empty() || name == "main" || name == "game" || name == "map") {
    Debug::error("Invalid custom audio context name: '" + name + "'");
    return nullptr;
  }

  if (custom_context_name_taken(name)) {
    Debug::error("An audio context named '" + name + "' already exists");
    return nullptr;
  }

  const Identifier custom_slots[MAX_CUSTOM_CONTEXTS] = { CUSTOM_1, CUSTOM_2, CUSTOM_3, CUSTOM_4 };
  for (const Identifier& slot : custom_slots) {
    if (audio_contexts.find(slot) == audio_contexts.end()) {
      auto context = std::make_shared<AudioContext>(slot, name);
      audio_contexts[slot] = context;
      return context;
    }
  }

  Debug::error("Cannot create audio context '" + name + "': "
      "the maximum of " + std::to_string(MAX_CUSTOM_CONTEXTS) + " custom audio contexts has been reached");
  return nullptr;
}

/**
 * \brief Immediately stops and destroys a custom audio context.
 *
 * All sounds and musics currently playing in it are stopped right away and
 * its effects are removed, freeing the underlying OpenAL resources. The
 * context is then removed from the registry, freeing its slot for reuse.
 * The AudioContext C++ object itself may still be kept alive by a Lua
 * reference to it: it is marked as removed so further use from Lua fails
 * with a clear error instead of silently doing nothing.
 * \param id The identifier of the custom context to remove. Removing a
 * built-in context (MAIN, GAME, MAP) has no effect.
 */
void AudioContext::remove_custom_context(const Identifier& id) {
  if (id == MAIN || id == GAME || id == MAP) {
    return;
  }

  auto it = audio_contexts.find(id);
  if (it == audio_contexts.end()) {
    return;
  }

  std::shared_ptr<AudioContext> context = it->second;
  context->stop_all_sounds();
  context->stop_all_musics();
  context->remove_all_effects();
  context->removed = true;
  audio_contexts.erase(it);
}

/**
 * \brief Returns whether a custom audio context with the given name
 * currently exists.
 * \param name The name to look for.
 * \return \c true if a live custom context has this name.
 */
bool AudioContext::custom_context_name_taken(const std::string& name) {
  for (const auto& kvp : audio_contexts) {
    if (kvp.second->name == name) {
      return true;
    }
  }
  return false;
}

/**
 * \brief Returns whether the maximum number of custom audio contexts has
 * been reached.
 * \return \c true if there is no free custom context slot left.
 */
bool AudioContext::custom_context_limit_reached() {
  int count = 0;
  for (const auto& kvp : audio_contexts) {
    if (kvp.first != MAIN && kvp.first != GAME && kvp.first != MAP) {
      ++count;
    }
  }
  return count >= MAX_CUSTOM_CONTEXTS;
}

/**
 * \brief Notifies audio contexts that a game just finished.
 */
void AudioContext::notify_game_finished() {
  // Stop the common music even if it's on the main context
  // because the sol.audio api uses the main context to play musics.
  // This is the normal behavior for Solarus since the beginning.
  auto common_music = audio_contexts[MAIN]->current_common_music;
  if (common_music != nullptr) {
    common_music->stop();
    audio_contexts[MAIN]->current_common_music = nullptr;
  }

  // Stop all musics and sounds from game and map contexts.
  audio_contexts[GAME]->stop_all_musics();
  audio_contexts[GAME]->stop_all_sounds();
  audio_contexts[MAP]->stop_all_musics();
  audio_contexts[MAP]->stop_all_sounds();
}

/**
 * \brief Notifies audio contexts that a map has just finished.
 */
void AudioContext::notify_map_finished() {
  audio_contexts[MAP]->stop_all_musics();
  audio_contexts[MAP]->stop_all_sounds();
}

/**
 * \brief Notifies audio contexts that Solarus has been suspended or unsuspended.
 * \param is_suspended true if Solarus is suspended.
 */
void AudioContext::notify_suspended(bool is_suspended) {
  for (const auto& kvp : audio_contexts) {
    kvp.second->set_pause_to_all_musics(is_suspended);
  }

  // Sounds share a single system-wide pause flag (as opposed to musics,
  // which are paused individually per context): update it once, then
  // apply it to every sound currently playing in every context.
  Sound::set_paused_by_system(is_suspended);
  for (const auto& kvp : audio_contexts) {
    kvp.second->update_sounds_paused_state();
  }
}

/**
 * \brief Notifies all audio contexts that the audio device has been disconnected.
 */
void AudioContext::notify_device_disconnected_to_all_contexts() {
  for (const auto& kvp : audio_contexts) {
    kvp.second->notify_device_disconnected();
  }
}

/**
 * \brief Notifies all audio contexts that the audio device has been reconnected.
 */
void AudioContext::notify_device_reconnected_to_all_contexts() {
  for (const auto& kvp : audio_contexts) {
    kvp.second->notify_device_reconnected();
  }
}

/**
 * \brief Default constructor.
 */
AudioContext::AudioContext()
  : identifier(MAIN), name("main") {
}

/**
 * \brief Constructor with a context identifier and name.
 * \param identifier The identifier of this context.
 * \param name The name of this context.
 */
AudioContext::AudioContext(Identifier identifier, std::string name)
  : identifier(identifier), name(std::move(name)) {
}

/**
 * \brief Updates sounds and musics if necessary.
 */
void AudioContext::update() {
  update_sounds();
  update_musics();
}

/**
 * \brief Returns the identifier for this context.
 */
const AudioContext::Identifier& AudioContext::get_identifier() const {
  return identifier;
}

/**
 * \brief Returns the name of this context.
 * \return "main", "game" or "map" for built-in contexts, or the
 * quest-given name for a custom one.
 */
const std::string& AudioContext::get_name() const {
  return name;
}

/**
 * \brief Returns whether this custom context has been removed.
 *
 * Always \c false for the built-in contexts (MAIN, GAME, MAP), which are
 * never removed.
 * \return \c true if this context was removed via remove_custom_context().
 */
bool AudioContext::is_removed() const {
  return removed;
}

/**
 * \brief Returns the name identifying this type in Lua.
 * \return The Lua type name.
 */
const std::string& AudioContext::get_lua_type_name() const {
  return LuaContext::audio_context_module_name;
}

/**
 * \brief Updates all sounds currently playing and removes the ones that are stopped.
 */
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

/**
 * \brief Updates all musics currently playing and removes the ones that are stopped.
 */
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

/**
 * \brief Plays a sound in this context.
 * \param sound A pointer to the Sound to play.
 */
void AudioContext::play_sound(SoundPtr sound) {
  current_sounds.remove(sound);  // To avoid duplicates.
  current_sounds.push_back(sound);

  apply_effects_to(*sound);

  sound->start();
}

/**
 * \brief Stops a sound in this context.
 * \param sound A pointer to the Sound to stop.
 */
void AudioContext::stop_sound(SoundPtr sound) {
  sound->stop();
  current_sounds.remove(sound);
}

/**
 * \brief Stops all the sounds currently playing in this context.
 */
void AudioContext::stop_all_sounds() {
  for (const auto& sound : current_sounds) {
    sound->stop();
  }
  current_sounds.clear();
}

/**
 * \brief Applies the current system/script pause state to all sounds
 * currently playing in this context.
 *
 * This must be called after Sound::set_paused_by_system() to actually
 * apply the new pause state to sounds already playing (that function only
 * updates the flag, since Sound has no static registry of instances).
 */
void AudioContext::update_sounds_paused_state() {
  for (const auto& sound : current_sounds) {
    sound->update_paused();
  }
}

/**
 * \brief Returns the music currently playing via the sol.audio API.
 * \return The current common music, or nullptr if none is playing.
 */
MusicPtr AudioContext::get_common_music() const {
  return current_common_music;
}

/**
 * \brief Plays a music via the sol.audio API, stopping any previously playing common music.
 * \param music The music to play.
 */
void AudioContext::play_common_music(MusicPtr music) {
  // Stops the current music if any
  if (current_common_music != nullptr) {
    current_common_music->stop();
    current_common_music = nullptr;
  }

  apply_effects_to(*music);

  current_common_music = music;
  current_common_music->start();
}

/**
 * \brief Plays a music via the sol.music API in this context.
 * \param music The music to play.
 */
void AudioContext::play_music(MusicPtr music) {
  current_musics.push_back(music);

  apply_effects_to(*music);

  music->start();
}

/**
 * \brief Stops the music currently playing via the sol.audio API.
 */
void AudioContext::stop_common_music() {
  if (current_common_music != nullptr) {
    current_common_music->stop();
    current_common_music = nullptr;
  }
}

/**
 * \brief Stops a specific music playing via the sol.music API in this context.
 * \param music The music to stop.
 */
void AudioContext::stop_music(MusicPtr music) {
  music->stop();
  current_musics.remove(music);
}

/**
 * \brief Stops all musics currently playing in this context, including the common music.
 */
void AudioContext::stop_all_musics() {
  if (current_common_music != nullptr) {
    current_common_music->stop();
    current_common_music = nullptr;
  }
  for (const auto& music : current_musics) {
    music->stop();
  }
  current_musics.clear();
}

/**
 * \brief Pauses or resumes all musics in this context.
 * \param is_paused \c true to pause all musics, \c false to resume them.
 */
void AudioContext::set_pause_to_all_musics(bool is_paused) {
  if (current_common_music != nullptr) {
    current_common_music->set_paused(is_paused);
  }
  for (const auto& music : current_musics) {
    music->set_paused(is_paused);
  }
}

bool AudioContext::is_effect_enabled(AudioEffectId id) const {
  return effects.count(id) > 0 || filters.count(id) > 0;
}

/**
 * \brief Returns whether a new effect of the given type could be added to
 * this context.
 *
 * Updating an effect that is already enabled is always allowed (it does not
 * consume an extra effect slot). Adding a genuinely new effect is only
 * allowed while this context has fewer than MAX_EFFECTS_PER_CONTEXT effects.
 * \param id The type of effect to add.
 * \return \c true if this effect can be added.
 */
bool AudioContext::can_add_new_effect(AudioEffectId id) const {
  if (is_effect_enabled(id)) {
    return true;
  }
  return (effects.size() + filters.size()) < MAX_EFFECTS_PER_CONTEXT;
}

void AudioContext::add_reverb_effect(ReverbPreset preset) {
  effects.insert({ AudioEffectId::REVERB, std::make_shared<ReverbAudioEffect>(preset) });
  warn_if_too_many_effects();
}

void AudioContext::add_chorus_effect(ChorusPreset preset) {
  effects.insert({ AudioEffectId::CHORUS, std::make_shared<ChorusAudioEffect>(preset) });
  warn_if_too_many_effects();
}

void AudioContext::set_reverb_preset(ReverbPreset preset) {
  auto it = effects.find(AudioEffectId::REVERB);
  if (it != effects.end()) {
    static_cast<ReverbAudioEffect*>(it->second.get())->set_preset(preset);
  }
}

void AudioContext::set_chorus_preset(ChorusPreset preset) {
  auto it = effects.find(AudioEffectId::CHORUS);
  if (it != effects.end()) {
    static_cast<ChorusAudioEffect*>(it->second.get())->set_preset(preset);
  }
}

void AudioContext::add_echo_effect(EchoPreset preset) {
  effects.insert({ AudioEffectId::ECHO, std::make_shared<EchoAudioEffect>(preset) });
  warn_if_too_many_effects();
}

void AudioContext::set_echo_preset(EchoPreset preset) {
  auto it = effects.find(AudioEffectId::ECHO);
  if (it != effects.end()) {
    static_cast<EchoAudioEffect*>(it->second.get())->set_preset(preset);
  }
}

void AudioContext::add_flanger_effect(FlangerPreset preset) {
  effects.insert({ AudioEffectId::FLANGER, std::make_shared<FlangerAudioEffect>(preset) });
  warn_if_too_many_effects();
}

void AudioContext::set_flanger_preset(FlangerPreset preset) {
  auto it = effects.find(AudioEffectId::FLANGER);
  if (it != effects.end()) {
    static_cast<FlangerAudioEffect*>(it->second.get())->set_preset(preset);
  }
}

/**
 * \brief Warns the quest author if this context has more effects than the
 * audio device can play at once.
 *
 * Each effect uses one auxiliary send of the sources. When the device grants
 * fewer sends than there are effects, the extra ones are not audible.
 * Only reported once per context.
 */
void AudioContext::warn_if_too_many_effects() {
  if (send_limit_warned || effects.size() <= static_cast<std::size_t>(Sound::max_send_count)) {
    return;
  }
  send_limit_warned = true;
  Logger::warning(
      "Audio context '" + name + "' has " + std::to_string(effects.size()) +
      " effects, but the audio device does not accept more than " +
      std::to_string(Sound::max_send_count) + " effects per audio context: " +
      "only the first " + std::to_string(Sound::max_send_count) + " will be audible.");
}

void AudioContext::add_low_pass_filter(float gain, float gainhf) {
  filters.insert({ AudioEffectId::LOW_PASS, std::make_shared<LowPassAudioFilter>(gain, gainhf) });
}

void AudioContext::set_low_pass_params(float gain, float gainhf) {
  auto it = filters.find(AudioEffectId::LOW_PASS);
  if (it != filters.end()) {
    static_cast<LowPassAudioFilter*>(it->second.get())->set_params(gain, gainhf);
  }
}

void AudioContext::add_high_pass_filter(float gain, float gainlf) {
  filters.insert({ AudioEffectId::HIGH_PASS, std::make_shared<HighPassAudioFilter>(gain, gainlf) });
}

void AudioContext::set_high_pass_params(float gain, float gainlf) {
  auto it = filters.find(AudioEffectId::HIGH_PASS);
  if (it != filters.end()) {
    static_cast<HighPassAudioFilter*>(it->second.get())->set_params(gain, gainlf);
  }
}

/**
 * \brief Binds the effects and filter currently enabled in this context to a
 * sound or music.
 *
 * Always overwrites the previous bindings, even when there is no effect
 * anymore, so that the source never keeps a handle to a destroyed slot.
 * \tparam T Sound or Music.
 * \param source_object The sound or music to update.
 */
template <typename T>
void AudioContext::apply_effects_to(T& source_object) const {
  std::vector<ALuint> slots;
  for (const auto& effect : effects) {
    slots.push_back(effect.second->get_auxiliary_slot());
  }
  source_object.set_auxiliary_effect_slots(std::move(slots));

  ALuint direct_filter = AL_FILTER_NULL;
  if (!filters.empty()) {
    direct_filter = filters.begin()->second->get_filter();
  }
  source_object.set_direct_filter(direct_filter);
}

/**
 * \brief Re-applies the current effects to everything playing in this context.
 *
 * Needed before destroying effects: OpenAL refuses to delete an auxiliary
 * slot that is still used by a source.
 */
void AudioContext::refresh_playing_effects() {
  for (const auto& sound : current_sounds) {
    apply_effects_to(*sound);
  }
  if (current_common_music != nullptr) {
    apply_effects_to(*current_common_music);
  }
  for (const auto& music : current_musics) {
    apply_effects_to(*music);
  }
}

/**
 * \brief Removes an effect or filter from this context and frees its
 * OpenAL resources.
 * \param id Type of the effect to remove.
 */
void AudioContext::remove_effect(AudioEffectId id) {
  // Keep the effect alive until the sources no longer use it.
  auto effect_it = effects.find(id);
  auto filter_it = filters.find(id);
  std::shared_ptr<AudioEffect> removed_effect;
  std::shared_ptr<AudioFilter> removed_filter;
  if (effect_it != effects.end()) {
    removed_effect = effect_it->second;
    effects.erase(effect_it);
  }
  if (filter_it != filters.end()) {
    removed_filter = filter_it->second;
    filters.erase(filter_it);
  }

  refresh_playing_effects();
  // removed_effect and removed_filter are destroyed here, freeing AL objects.
}

/**
 * \brief Removes all effects and filters from this context and frees their
 * OpenAL resources.
 */
void AudioContext::remove_all_effects() {
  auto removed_effects = std::move(effects);
  auto removed_filters = std::move(filters);
  effects.clear();
  filters.clear();

  refresh_playing_effects();
  // removed_effects and removed_filters are destroyed here, freeing AL objects.
}

/**
 * \brief Notifies all musics in this context that the global music volume has changed.
 */
void AudioContext::notify_music_global_volume_changed() {
  if (current_common_music != nullptr) {
    current_common_music->notify_global_volume_changed();
  }
  for (const auto& music: current_musics) {
    music->notify_global_volume_changed();
  }
}

/**
 * \brief Notifies all sounds in this context that the global sound volume has changed.
 */
void AudioContext::notify_sound_global_volume_changed() {
  // Sound cannot be impacted on global volume?
}

/**
 * \brief Notifies all musics and sounds in this context that the audio device has been disconnected.
 */
void AudioContext::notify_device_disconnected() {
  if (current_common_music != nullptr) {
    current_common_music->notify_device_disconnected();
  }
  for (const auto& music: current_musics) {
    music->notify_device_disconnected();
  }
  for (const auto& sound: current_sounds) {
    sound->notify_device_disconnected();
  }
}

/**
 * \brief Notifies all musics and sounds in this context that the audio device has been reconnected.
 */
void AudioContext::notify_device_reconnected() {
  if (current_common_music != nullptr) {
    current_common_music->notify_device_reconnected();
  }
  for (const auto& music: current_musics) {
    music->notify_device_reconnected();
  }
  for (const auto& sound: current_sounds) {
    sound->notify_device_reconnected();
  }
}

/**
 * \brief Destructor. Stops all sounds and musics before destruction.
 */
AudioContext::~AudioContext() {
  stop_all_sounds();
  stop_all_musics();
}

} // namespace Solarus
