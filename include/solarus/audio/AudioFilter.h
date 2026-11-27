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

#ifndef SOLARUS_AUDIO_FILTER_H
#define SOLARUS_AUDIO_FILTER_H

#include "solarus/audio/ALWrapper.h"
#include "solarus/audio/AudioEffect.h"

namespace Solarus {

class AudioFilter {
  public:
    explicit AudioFilter(AudioEffectId id);
    virtual ~AudioFilter();

    AudioFilter(const AudioFilter&) = delete;
    AudioFilter& operator=(const AudioFilter&) = delete;

    ALuint get_filter() const;

  protected:
    AudioEffectId id;
    ALuint filter;
};

} // namespace Solarus

#endif
