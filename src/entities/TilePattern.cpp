/*
 * Copyright (C) 2006-2019 Christopho, Solarus - http://www.solarus-games.org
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
#include "solarus/core/Debug.h"
#include "solarus/core/Geometry.h"
#include "solarus/entities/AnimatedTilePattern.h"
#include "solarus/entities/GroundInfo.h"
#include "solarus/entities/TilePattern.h"
#include "solarus/graphics/Surface.h"
#include <sstream>

namespace Solarus {

/**
 * \brief Constructor.
 *
 * It is called by the subclasses.
 *
 * \param ground Kind of ground.
 * \param size Size of the pattern in pixels (must be a multiple of 8).
 */
TilePattern::TilePattern(Ground ground, const Size& size):
  ground(ground),
  size(size) {

  // Check the width and the height.
  if (size.width <= 0 || size.height <= 0
      || size.width % 8 != 0 || size.height % 8 != 0) {
    std::ostringstream oss;
    oss << "Invalid tile pattern: the size is ("
        << size.width << "x" << size.height <<
        ") but should be positive and multiple of 8 pixels";
    Debug::die(oss.str());
  }
}

/**
 * \brief Destructor.
 */
TilePattern::~TilePattern() {
}

/**
 * \brief Returns the width of the tile pattern.
 * \return The width of the pattern.
 */
int TilePattern::get_width() const {
  return size.width;
}

/**
 * \brief Returns the height of the tile pattern.
 * \return The height of the pattern.
 */
int TilePattern::get_height() const {
  return size.height;
}

/**
 * \brief Returns the size of the tile pattern.
 * \return The size of the pattern.
 */
const Size& TilePattern::get_size() const {
  return size;
}

/**
 * \brief Returns the king of ground of this tile pattern.
 * \return The ground of this tile pattern
 */
Ground TilePattern::get_ground() const {
  return ground;
}

/**
 * \brief Updates this tile pattern.
 *
 * This function is called repeatedly by non-optimized tiles using the pattern.
 *
 * It does nothing by default.
 */
void TilePattern::update() {
}

/**
 * \brief Returns whether this tile pattern is animated, i.e. not always drawn
 * the same way.
 *
 * Non-animated tiles may be rendered faster by using intermediate surfaces
 * that are drawn only once.
 * This function should return false if the tile pattern is always drawn the same way.
 * Returns true by default.
 *
 * \return true if this tile pattern is animated
 */
bool TilePattern::is_animated() const {
  return true;
}

/**
 * \brief Returns whether tiles having this tile pattern are drawn at their
 * position.
 *
 * Usually, this function returns true, and when it is the case, draw() is
 * called only for tiles that are located in the current viewport.
 *
 * However, some tile patterns may want to be drawn even when they are not
 * in the viewport, typically to make an illusion of movement like parallax
 * scrolling.
 *
 * \return true if tiles having this pattern are drawn where they are placed
 */
bool TilePattern::is_drawn_at_its_position() const {
  return true;
}

/**
 * \brief Fills a rectangle by repeating this tile pattern.
 * \param dst_surface The destination surface.
 * \param dst_position Coordinates of the rectangle to fill in \c dst_surface.
 * \param tileset The tileset to use.
 * \param viewport Coordinates of the top-left corner of \c dst_surface
 * relative to the map (may be used for scrolling tiles).
 */
void TilePattern::fill_surface(
    const SurfacePtr& dst_surface,
    const Rectangle& dst_position,
    const Tileset& tileset,
    const Point& viewport,
    bool flip_x,
    bool flip_y,
    int rotation
    ) const {
  Point dst;

  // A 90/270 degree rotation swaps the effective width/height of each
  // repeated cell. The caller is responsible for sizing dst_position as a
  // multiple of this effective cell size (see Tile/DynamicTile).
  const bool rotation_swaps_size = (rotation % 180) == 90;
  const int cell_width = rotation_swaps_size ? get_height() : get_width();
  const int cell_height = rotation_swaps_size ? get_width() : get_height();

  int limit_x = dst_position.get_x() + dst_position.get_width();
  int limit_y = dst_position.get_y() + dst_position.get_height();

  // Each repeated cell is flipped/rotated independently: this is what
  // makes a resized tile (whose pattern is tiled several times) look
  // right, as opposed to transforming the whole filled rectangle as a
  // single block.
  for (int y = dst_position.get_y();
       y < limit_y;
       y += cell_height) {
    dst.y = y;
    for (int x = dst_position.get_x();
         x < limit_x;
         x += cell_width) {
      dst.x = x;
      draw(dst_surface, dst, tileset, viewport, flip_x, flip_y, rotation);
    }
  }
}

/**
 * \brief Draws a region of a surface onto another one, optionally flipped
 * and/or rotated.
 *
 * When there is neither flip nor rotation, this is equivalent to a plain
 * Drawable::draw_region() call. A pure flip mirrors the image in place:
 * the destination rectangle (top-left position and size) is unchanged,
 * only its content is flipped. A rotation is applied around the center of
 * the destination cell: for 90/270 degree rotations, this naturally swaps
 * the on-screen bounding box, which is why \c dst_size (rather than
 * \c src_region's size) gives the destination cell's size.
 *
 * \param src_surface The surface to draw a region of (e.g. a tileset image).
 * \param src_region The region of \c src_surface to draw, in its native
 * (unrotated) orientation.
 * \param dst_surface The destination surface.
 * \param dst_position Top-left corner of the destination cell on
 * \c dst_surface.
 * \param dst_size Size of the destination cell (swapped relative to
 * \c src_region's size when \c rotation is 90 or 270).
 * \param flip_x \c true to flip the image horizontally.
 * \param flip_y \c true to flip the image vertically.
 * \param rotation Rotation to apply, in degrees clockwise: one of
 * 0, 90, 180, 270.
 */
void TilePattern::draw_region_transformed(
    const SurfacePtr& src_surface,
    const Rectangle& src_region,
    const SurfacePtr& dst_surface,
    const Point& dst_position,
    const Size& dst_size,
    bool flip_x,
    bool flip_y,
    int rotation
) {
  if (!flip_x && !flip_y && rotation == 0) {
    src_surface->draw_region(src_region, dst_surface, dst_position);
    return;
  }

  const Scale scale(flip_x ? -1.0f : 1.0f, flip_y ? -1.0f : 1.0f);
  const Point origin(src_region.get_width() / 2, src_region.get_height() / 2);

  if (rotation == 0) {
    // Mirroring only: the destination rectangle is unchanged, only its
    // content is flipped.
    src_surface->draw_region(src_region, dst_surface, dst_position, scale, origin);
    return;
  }

  // Rotation (with optional flip): the source region keeps its native
  // orientation and is rotated as a whole around its own center, which
  // naturally swaps the on-screen bounding box for 90/270 degree steps.
  const Point cell_center = dst_position + Point(dst_size.width / 2, dst_size.height / 2);
  const Point unrotated_top_left = cell_center - origin;
  // Drawable::draw_region() expects radians, counter-clockwise (the
  // engine-wide Drawable::rotation convention), whereas tile rotation is
  // stored as degrees, clockwise.
  const double rotation_radians = -Geometry::degrees_to_radians(rotation);
  src_surface->draw_region(src_region, dst_surface, unrotated_top_left, scale, origin, rotation_radians);
}

}

