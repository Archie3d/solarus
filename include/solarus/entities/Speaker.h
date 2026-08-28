/*
 * Copyright (C) 2006-2026 Christopho, Solarus - http://www.solarus-games.org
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
#ifndef SOLARUS_SPEAKER_H
#define SOLARUS_SPEAKER_H

#include "solarus/core/Common.h"
#include "solarus/entities/Entity.h"
#include "solarus/audio/SoundPtr.h"
#include <string>

namespace Solarus {

/**
 * \brief An invisible entity that plays a sound whose volume and panning
 * depend on its distance from the camera.
 *
 * A speaker simulates 2D spatial audio: the sound is at full volume within
 * \c inner_radius of the camera, silent beyond \c outer_radius, and fades
 * linearly in between. It is also panned left or right depending on its
 * horizontal offset from the camera.
 */
class Speaker: public Entity {

  public:

    static constexpr EntityType ThisType = EntityType::SPEAKER;
    static constexpr const char module_name[] = "sol.speaker";

    Speaker(
        const std::string& name,
        int layer,
        const Point& xy,
        const std::string& sound_id,
        bool looped,
        int inner_radius,
        int outer_radius,
        double gain
    );

    virtual EntityType get_type() const override;

    virtual bool is_obstacle_for(Entity& other) override;
    virtual void update() override;
    virtual void notify_map_started(Map& map, const std::shared_ptr<Destination>& destination) override;
    virtual void notify_enabled(bool enabled) override;
    virtual void notify_being_removed() override;

    const std::string& get_sound_id() const;
    void set_sound_id(const std::string& sound_id);
    bool is_looped() const;
    int get_inner_radius() const;
    void set_inner_radius(int inner_radius);
    int get_outer_radius() const;
    void set_outer_radius(int outer_radius);
    double get_gain() const;
    void set_gain(double gain);

    void start();
    void stop();
    void set_paused(bool paused);

  private:

    void update_spatialization();

    std::string sound_id;    /**< Id of the sound to play. */
    bool looped;              /**< Whether the sound should be played in a loop. */
    int inner_radius;         /**< Distance from the camera below which the sound is at full volume. */
    int outer_radius;         /**< Distance from the camera beyond which the sound is silent. */
    double gain;              /**< Extra volume multiplier in [0.0, 1.0], applied on top of the
                                * distance-based volume. */
    SoundPtr sound;            /**< The currently playing sound instance, or nullptr. */
};

}

#endif
