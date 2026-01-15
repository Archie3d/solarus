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

#ifndef SOLARUS_AUDIO_CONTEXT_H
#define SOLARUS_AUDIO_CONTEXT_H

#include "solarus/audio/MusicPtr.h"
#include "solarus/audio/SoundPtr.h"
#include <list>
#include <map>

namespace Solarus {

class AudioContext {
  public:
    enum Identifier {
      MAIN,
      GAME,
      MAP,
    };

    AudioContext();
    AudioContext(Identifier identifier);
    ~AudioContext();

    static void initialize();
    static void quit();
    static void update_all();
    static std::shared_ptr<AudioContext> get_context(const Identifier& identifier);

    void update();

    void play_sound(SoundPtr sound);
    void stop_sound(SoundPtr sound);
    void stop_all_sounds();

    MusicPtr get_common_music() const;
    void play_common_music(MusicPtr music);
    void play_music(MusicPtr music);
    void stop_common_music();
    void stop_music(MusicPtr music);
    void stop_all_musics();

  private:
    void update_sounds();
    void update_musics();

    static std::map<AudioContext::Identifier, std::shared_ptr<AudioContext>> audio_contexts;

    Identifier identifier;              /**< Identifier for this context. */
    std::list<SoundPtr> current_sounds; /**< The sounds currently playing. */

    MusicPtr current_common_music;   /**< Music currently playing from sol.audio api */
    std::list<MusicPtr> current_musics; /**< The musics currently playing from sol.music.api */
};

} // namespace Solarus

#endif
