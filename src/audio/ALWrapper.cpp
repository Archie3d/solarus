/*
 * Copyright (C) 2006-2025 Metallizer, Solarus - http://www.solarus-games.org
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
#include "solarus/core/Debug.h"
#include <sstream>

namespace Solarus {

/**
 * EAX and effect procedure pointers
 */
static LPALGENAUXILIARYEFFECTSLOTS alGenAuxiliaryEffectSlots;
static LPALGENEFFECTS alGenEffects;
static LPALDELETEEFFECTS alDeleteEffects;
static LPALEFFECTI alEffecti;

/**
 * Init the EAX effect system by retrieving procedure pointers
 */
void ALWrapper::init_eax_system() {
  alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alGetProcAddress("alGenAuxiliaryEffectSlots");
  alGenEffects = (LPALGENEFFECTS)alGetProcAddress("alGenEffects");
  alDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");
  alEffecti = (LPALEFFECTI)alGetProcAddress("alEffecti");
}

/**
 * Clean all previous errors in the context
 */
void ALWrapper::clean_errors() {
  alGetError();
}

/**
 * Check for errors and print it in the debug standard output
 * \param message The error message to display
 * \return The AL error
 */
ALenum ALWrapper::check_for_errors(const std::string& message) {
  ALenum error = alGetError();
  if (error != AL_NO_ERROR) {
    std::ostringstream oss;
    oss << message << ": " << std::hex << error;
    Debug::error(oss.str());
  }
  return error;
}

ALenum ALWrapper::generate_buffers(ALsizei n, ALuint *buffers) {
  clean_errors();
  alGenBuffers(n, buffers);
  return check_for_errors("Generating n buffers");
}

ALenum ALWrapper::delete_buffers(ALsizei n, const ALuint *buffers) {
  clean_errors();
  alDeleteBuffers(n, buffers);
  return check_for_errors("Deleting n buffers");
}

ALenum ALWrapper::set_buffer_data(ALuint buffer, ALenum format, const ALvoid *data, ALsizei size, ALsizei samplerate) {
  clean_errors();
  alBufferData(buffer, format, data, size, samplerate);
  return check_for_errors("Setting data for buffer");
}

ALenum ALWrapper::queue_source_buffers(ALuint source, ALsizei nb, const ALuint *buffers) {
  clean_errors();
  alSourceQueueBuffers(source, nb, buffers);
  return check_for_errors("Queuing source buffers");
}

ALenum ALWrapper::unqueue_source_buffers(ALuint source, ALsizei nb, ALuint *buffers) {
  clean_errors();
  alSourceUnqueueBuffers(source, nb, buffers);
  return check_for_errors("Unqueuing source buffers");
}

ALenum ALWrapper::generate_sources(ALsizei n, ALuint *sources) {
  clean_errors();
  alGenSources(n, sources);
  return check_for_errors("Generating n sources");
}

ALenum ALWrapper::delete_sources(ALsizei n, const ALuint *sources) {
  clean_errors();
  alDeleteSources(n, sources);
  return check_for_errors("Deleting n sources");
}

ALenum ALWrapper::get_source_int(ALuint source, ALenum param, ALint *value) {
  clean_errors();
  alGetSourcei(source, param, value);
  return check_for_errors("Getting source param");
}

ALenum ALWrapper::set_source_int(ALuint source, ALenum param, ALint value) {
  clean_errors();
  alSourcei(source, param, value);
  return check_for_errors("Setting source param int");
}

ALenum ALWrapper::set_source_float(ALuint source, ALenum param, ALfloat value) {
  clean_errors();
  alSourcef(source, param, value);
  return check_for_errors("Setting source param float");
}

ALenum ALWrapper::set_source_vector3(ALuint source, ALenum param, ALfloat x, ALfloat y, ALfloat z) {
  clean_errors();
  alSource3f(source, param, x, y, z);
  return check_for_errors("Setting source param vector3");
}

ALenum ALWrapper::set_listener_float(ALenum param, ALfloat value) {
  clean_errors();
  alListenerf(param, value);
  return check_for_errors("Setting listener param float");
}

ALenum ALWrapper::play_source(ALuint source) {
  clean_errors();
  alSourcePlay(source);
  return check_for_errors("Playing source");
}

ALenum ALWrapper::pause_source(ALuint source) {
  clean_errors();
  alSourcePause(source);
  return check_for_errors("Pausing source");
}

ALenum ALWrapper::stop_source(ALuint source) {
  clean_errors();
  alSourceStop(source);
  return check_for_errors("Stopping source");
}

ALenum ALWrapper::generate_effect_slots(ALsizei n, ALuint *slots) {
  clean_errors();
  alGenAuxiliaryEffectSlots(n, slots);
  return check_for_errors("Generating effect slots");
}

} // namepsace Solarus
