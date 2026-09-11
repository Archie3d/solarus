/*
 * Copyright (C) 2014-2026 Christopho, Solarus - http://www.solarus-games.org
 *
 * Solarus Quest Editor is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Solarus Quest Editor is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#include "entities/speaker.h"
#include <QPainter>

namespace SolarusEditor {

/**
 * @brief Constructor.
 * @param map The map containing the entity.
 * @param index Index of the entity in the map.
 */
Speaker::Speaker(MapModel& map, const EntityIndex& index) :
  EntityModel(map, index, EntityType::SPEAKER) {

  set_origin(QPoint(8, 8));

  // No sprite, shape or image set: the base class falls back to drawing
  // the generic "entity_speaker" icon.
}

/**
 * @copydoc EntityModel::draw
 *
 * Reimplemented to show the inner and outer sound radius when the
 * speaker is selected or hovered.
 */
void Speaker::draw(QPainter& painter, bool highlighted) const {

  EntityModel::draw(painter, highlighted);

  if (!highlighted) {
    return;
  }

  const int inner_radius = get_field("inner_radius").toInt();
  const int outer_radius = get_field("outer_radius").toInt();
  const QPoint center(get_width() / 2, get_height() / 2);

  painter.save();
  painter.setBrush(Qt::NoBrush);

  if (outer_radius > 0) {
    QPen outer_pen(QColor(0, 191, 255), 2, Qt::DashLine);
    outer_pen.setCosmetic(true);
    painter.setPen(outer_pen);
    painter.drawEllipse(center, outer_radius, outer_radius);
  }

  if (inner_radius > 0) {
    QPen inner_pen(QColor(255, 128, 0), 2, Qt::SolidLine);
    inner_pen.setCosmetic(true);
    painter.setPen(inner_pen);
    painter.drawEllipse(center, inner_radius, inner_radius);
  }

  painter.restore();
}

}
