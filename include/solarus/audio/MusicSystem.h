/*
 * Copyright (C) 2006-2025 Christopho, Solarus - http://www.solarus-games.org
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
#ifndef SOLARUS_MUSIC_SYSTEM_H
#define SOLARUS_MUSIC_SYSTEM_H

#include "solarus/core/Common.h"
#include "solarus/audio/Music.h"
#include "solarus/audio/MusicPtr.h"
#include "solarus/audio/Sound.h"
#include "solarus/lua/ScopedLuaRef.h"
#include <string>

namespace Solarus {

class SOLARUS_API MusicSystem {
  
  public:
    static void initialize();
    static void quit();
    static bool is_initialized();
    static void find_music_file(const std::string& music_id, std::string& file_name, Music::Format& format);
    static bool exists(const std::string& music_id);

    static double get_global_volume();
    static void set_global_volume(double volume);

    // Legacy methods still used by editor
    static void play(const std::string& music_id, bool loop);
    static void stop_playing();

  private:
    static bool initialized;                     /**< If the music system is initialized to prevent errors while controlling playback. */
    static double global_volume;                 /**< Global volume for all musics, can be modified in settings by the player. */
};

}

#endif
