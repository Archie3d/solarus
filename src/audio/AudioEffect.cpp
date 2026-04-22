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
#include "solarus/audio/AudioEffect.h"
#include "solarus/core/Debug.h"
#include "solarus/core/Logger.h"

namespace Solarus
{

/**
 * \brief Default constructor.
 */
AudioEffect::AudioEffect()
  : identifier(NONE) {
}

/**
 * \brief Constructor with a context identifier.
 * \param identifier The identifier of this context.
 */
AudioEffect::AudioEffect(Identifier identifier)
  : identifier(identifier) {
  
  if (identifier == REVERB) {
    create_reverb_effect(EFX_REVERB_PRESET_ARENA);
    create_slot();
  }
}

void AudioEffect::create_reverb_effect(EFXEAXREVERBPROPERTIES props) {
  ALWrapper::generate_effect(1, &effect, "test");

  ALWrapper::set_effect_int(effect, AL_EFFECT_TYPE, AL_EFFECT_REVERB, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_DENSITY, props.flDensity, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_DIFFUSION, props.flDiffusion, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_GAIN, props.flGain, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_GAINHF, props.flGainHF, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_DECAY_TIME, props.flDecayTime, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_DECAY_HFRATIO, props.flDecayHFRatio, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_REFLECTIONS_GAIN, props.flReflectionsGain, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_REFLECTIONS_DELAY, props.flReflectionsDelay, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_LATE_REVERB_GAIN, props.flLateReverbGain, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_LATE_REVERB_DELAY, props.flLateReverbDelay, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_AIR_ABSORPTION_GAINHF, props.flAirAbsorptionGainHF, "test");
  ALWrapper::set_effect_float(effect, AL_REVERB_ROOM_ROLLOFF_FACTOR, props.flRoomRolloffFactor, "test");
  ALWrapper::set_effect_int(effect, AL_REVERB_DECAY_HFLIMIT, props.iDecayHFLimit, "test");
}

void AudioEffect::create_slot() {
  // Create effect slot
  ALWrapper::generate_effect_slots(1, &auxiliary_slot, "test");

  // Bind effect to slot
  ALWrapper::set_effect_slot_int(auxiliary_slot, AL_EFFECTSLOT_EFFECT, effect, "test");
}

const ALuint& AudioEffect::get_auxiliary_slot() const {
  return auxiliary_slot;
}

} // namespace Solarus
