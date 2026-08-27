/*
 * Copyright (C) 2014-2018 Christopho, Solarus - http://www.solarus-games.org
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
#include "entities/shop_treasure.h"
#include <QFontMetrics>
#include <QPainter>

namespace SolarusEditor {

/**
 * @brief Constructor.
 * @param map The map containing the entity.
 * @param index Index of the entity in the map.
 */
ShopTreasure::ShopTreasure(MapModel& map, const EntityIndex& index) :
  EntityModel(map, index, EntityType::SHOP_TREASURE) {

  set_size(QSize(32, 32));

  DrawShapeInfo info;
  info.enabled = true;
  info.background_color = QColor(224, 108, 72);
  info.between_border_color = QColor(184, 96, 96);
  set_draw_shape_info(info);
  set_traversable(false);
}

/**
 * @copydoc EntityModel::set_initial_values
 */
void ShopTreasure::set_initial_values() {

  EntityModel::set_initial_values();

  // The default price in the data file format is poor (0).
  set_field("price", 10);
}

/**
 * @copydoc EntityModel::draw
 *
 * A shop treasure always has a treasure ("treasure_name" is mandatory for
 * this entity type), so instead of the generic entity_shop_treasure.png
 * icon, this shows the sprite of the treasure actually sold, centered on
 * the entity's background shape.
 */
void ShopTreasure::draw(QPainter& painter, bool highlighted) const {

  // Background and border (no pixmap: the shape has none, see below).
  EntityModel::draw(painter, highlighted);

  QPixmap treasure_image;
  QPoint treasure_origin;
  int icon_bottom_y = get_height();
  if (get_treasure_sprite_image(treasure_image, treasure_origin)) {
    // Center the treasure sprite in the entity. Its own origin point is
    // ignored here: it only matters when the sprite is animated on the
    // map, not for this static icon.
    const QPoint dst_top_left(
          (get_width() - treasure_image.width()) / 2,
          (get_height() - treasure_image.height()) / 2);
    painter.drawPixmap(dst_top_left, treasure_image);
    icon_bottom_y = dst_top_left.y() + treasure_image.height();
  }
  else {
    // No usable treasure sprite (e.g. missing resource): fall back to the
    // generic icon, drawn once and centered (draw_as_icon() would tile it
    // to fill the whole 32x32 entity, repeating it 2x2 times).
    icon_bottom_y = draw_fallback_icon(painter);
  }

  draw_price(painter, icon_bottom_y);
}

/**
 * @brief Draws the generic shop treasure icon once, centered in the entity.
 * @param painter The painter to draw.
 * @return The y coordinate (relative to the entity) of the bottom of the
 * icon that was drawn.
 */
int ShopTreasure::draw_fallback_icon(QPainter& painter) const {

  if (fallback_icon.isNull()) {
    fallback_icon = QPixmap(":/images/entity_shop_treasure.png");
  }

  // The icon file is drawn at double resolution (as for other entity
  // icons), so scale it down by 8 and center it in the entity.
  painter.scale(0.125, 0.125);
  const int x = get_width() * 8 / 2 - fallback_icon.width() / 2;
  const int y = get_height() * 8 / 2 - fallback_icon.height() / 2;
  painter.drawPixmap(x, y, fallback_icon);
  painter.scale(8, 8);

  return (y + fallback_icon.height()) / 8;
}

/**
 * @brief Draws the price of this shop treasure, 12 pixels below its icon.
 * @param painter The painter to draw.
 * @param icon_bottom_y Y coordinate (relative to the entity) of the bottom
 * of the icon drawn above.
 */
void ShopTreasure::draw_price(QPainter& painter, int icon_bottom_y) const {

  const QString price_text = get_field("price").toString();

  QFont font = painter.font();
  font.setPixelSize(8);
  const QFontMetrics metrics(font);
  const int text_width = metrics.horizontalAdvance(price_text);
  const int x = (get_width() - text_width) / 2;
  const int y = icon_bottom_y + metrics.ascent();

  // Draw a thin dark outline so the price stays legible above any
  // map background, then the price itself in white on top.
  painter.save();
  painter.setFont(font);
  painter.setPen(Qt::black);
  for (int dx = -1; dx <= 1; ++dx) {
    for (int dy = -1; dy <= 1; ++dy) {
      if (dx != 0 || dy != 0) {
        painter.drawText(x + dx, y + dy, price_text);
      }
    }
  }
  painter.setPen(Qt::white);
  painter.drawText(x, y, price_text);
  painter.restore();
}

}
