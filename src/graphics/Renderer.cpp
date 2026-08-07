/*
 * Copyright (C) 2018-2020 std::gregwar, Solarus - http://www.solarus-games.org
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
#include <solarus/graphics/Renderer.h>
#include <solarus/graphics/Shader.h>
#include <solarus/graphics/Surface.h>
#include <solarus/graphics/Video.h>
#include <solarus/core/Geometry.h>

#include <cmath>

namespace Solarus {
Renderer::Renderer() {

}

Renderer::~Renderer() {

}

std::array<glm::vec2, 4> Renderer::compute_line_quad(const Point& p1, const Point& p2, float thickness) {

  glm::vec2 a = p1;
  glm::vec2 b = p2;
  glm::vec2 dir = b - a;
  float len = glm::length(dir);
  if (len < 1e-4f) {
    // Degenerate line: p1 and p2 are (almost) the same point.
    // Draw a small square dot instead of dividing by zero.
    dir = glm::vec2(1.0f, 0.0f);
  } else {
    dir /= len;
  }

  const glm::vec2 normal(-dir.y, dir.x);
  const glm::vec2 n = normal * (thickness / 2.0f);
  const glm::vec2 ext = dir * (thickness / 2.0f);  // square-cap extension

  return { a - ext + n, a - ext - n, b + ext - n, b + ext + n };
}

std::vector<glm::vec2> Renderer::compute_circle_points(const Point& center, int radius) {
  const int segments = std::max(32, static_cast<int>(std::ceil(Geometry::PI * radius)));
  std::vector<glm::vec2> points;
  points.reserve(segments);
  const float cx = static_cast<float>(center.x);
  const float cy = static_cast<float>(center.y);
  const float r  = static_cast<float>(radius);
  for (int i = 0; i < segments; ++i) {
    const float angle = static_cast<float>(Geometry::TWO_PI * i / segments);
    points.push_back(glm::vec2(cx + r * std::cos(angle), cy + r * std::sin(angle)));
  }
  return points;
}

}
