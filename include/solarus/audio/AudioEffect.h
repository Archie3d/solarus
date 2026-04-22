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

#ifndef SOLARUS_AUDIO_EFFECT_H
#define SOLARUS_AUDIO_EFFECT_H

#include "solarus/audio/ALWrapper.h"

namespace Solarus {

class AudioEffect {
  public:
    /**
     * \brief Types of audio effects
     */
    enum Identifier {
      NONE,
      REVERB,
      ECHO,
      DELAY,
      CHORUS,
      FLANGER,
    };

    AudioEffect();
    AudioEffect(Identifier identifier);

    const ALuint& get_auxiliary_slot() const;

  private:
    void create_reverb_effect(EFXEAXREVERBPROPERTIES props);
    void create_slot();

    Identifier identifier;              /**< Identifier for this effect. */
    ALuint effect;                      /**< AL effect */
    ALuint auxiliary_slot;              /**< AL auxiliary slot */

};
    
} // namespace Solarus

#endif
