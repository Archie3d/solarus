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
#pragma once
#include <array>
#include <memory>
#include <vector>
#include <solarus/graphics/SurfaceImpl.h>
#include <solarus/graphics/DrawProxies.h>
#include <solarus/graphics/SDLPtrs.h>
#include <solarus/graphics/Color.h>
#include <solarus/graphics/Drawable.h>
#include <glm/vec2.hpp>

namespace Solarus {

/**
 * @brief Abstraction of the rendering device
 *
 * All renderers will implement this interface
 */
class Renderer
{
public:
  explicit Renderer();

  /**
   * @brief Creates a surface implementation as rendertarget
   * @param width texture width
   * @param height texture height
   * @return the surface impl
   */
  virtual SurfaceImplPtr create_texture(int width, int height, int margin) = 0;

  /**
   * @brief Create a surface implementation as static texture
   * @param surface a SDL surface containing the pixels data, ownership is taken
   * @return the surface impl
   */
  virtual SurfaceImplPtr create_texture(SDL_Surface_UniquePtr&& surface) = 0;

  /**
   * @brief Create a special surface impl that represent the screen
   * @param window the window
   * @param width width of the render region
   * @param height height of the render region
   * @return the surface impl
   */
  virtual SurfaceImplPtr create_window_surface(SDL_Window* window, int width, int height) = 0;

  /**
   * @brief Create a shader from the shader id, loading it from disk
   * @param shader_id the shader id
   * @return the shader
   */
  virtual ShaderPtr create_shader(const std::string& shader_id) = 0;

  /**
   * @brief Create a shader from source
   * @param vertex_source vertex source
   * @param fragment_source fragment source
   * @param scaling_factor the scaling factor for this shader
   * @return the shader
   */
  virtual ShaderPtr create_shader(const std::string& vertex_source, const std::string& fragment_source, double scaling_factor) = 0;


  /**
   * @brief draw a surface on another
   * @param dst the destination surface
   * @param src the source surface
   * @param infos the draw parameters
   */
  virtual void draw(SurfaceImpl& dst, const SurfaceImpl& src, const DrawInfos& infos) = 0;

  /**
   * @brief clear a surface
   * @param dst surface to clear
   */
  virtual void clear(SurfaceImpl& dst) = 0;

  /**
   * @brief fill a surface with a solid color
   * @param dst surface to fill
   * @param color color to use
   * @param where region to fill
   * @param mode mode to use when blitting color
   */
  virtual void fill(SurfaceImpl& dst, const Color& color, const Rectangle& where, BlendMode mode = BlendMode::BLEND) = 0;

  /**
   * @brief draw a straight line of a given thickness on a surface
   * @param dst surface to draw on
   * @param p1 first endpoint, in dst's pixel coordinates
   * @param p2 second endpoint, in dst's pixel coordinates
   * @param thickness line thickness in pixels (>= 1)
   * @param color line color
   * @param mode mode to use when blitting color
   */
  virtual void draw_line(SurfaceImpl& dst, const Point& p1, const Point& p2, float thickness, const Color& color, BlendMode mode = BlendMode::BLEND) = 0;

  /**
   * @brief draw a circle on a surface
   * @param dst surface to draw on
   * @param center center point in dst's pixel coordinates
   * @param radius radius in pixels (>= 1)
   * @param thickness outline thickness in pixels (>= 1, ignored when filled)
   * @param color circle color
   * @param filled true to fill the disk, false to draw the outline only
   * @param mode blend mode
   */
  virtual void draw_circle(SurfaceImpl& dst, const Point& center, int radius, float thickness, const Color& color, bool filled, BlendMode mode = BlendMode::BLEND) = 0;

  /**
   * @brief get this renderer name
   * @return the name
   */
  virtual std::string get_name() const = 0;

  /**
   * @brief get the default terminal of this renderer, meaning default DrawProxy, plain draw
   * @return  the terminal
   */
  virtual const DrawProxy& default_terminal() const = 0;

  /**
   * @brief present the render result to the window
   * @param window the window
   */
  virtual void present(SDL_Window* window) = 0;

  /**
   * @brief Enables or disables vertical synchronization.
   * @param enabled true to enable vsync, false to disable.
   */
  virtual void set_vsync(bool /*enabled*/) {}

  /**
   * @brief event called when the window is resized
   * @param viewport the region of the window that should be the renderer output
   */
  virtual void on_window_size_changed(const Rectangle& viewport) = 0;

  /**
   * @brief tells the renderer that a surface has been freed
   * @param surf the freed surface
   */
  virtual void invalidate(const SurfaceImpl& surf) = 0;

  /**
  * @brief Notifies the renderer a target setting has changed
  * @param surf
  */
  virtual void notify_target_changed(const SurfaceImpl& surf) = 0;

  /**
   * @brief bind a surface as opengl target
   * @param surf the surface to bind
   */
  virtual void bind_as_gl_target(SurfaceImpl& surf) = 0;

  /**
   * @brief bind a surface as opengl texture
   * @param surf the surface to bind
   */
  virtual void bind_as_gl_texture(const SurfaceImpl& surf) = 0;

  /**
   * @brief tells if this renderer needs the window to be shown to operate on
   *  offscreen textures
   * @return
   */
  virtual bool needs_window_workaround() const {
    return false;
  }
  virtual ~Renderer();

protected:

  /**
   * @brief compute the 4 corners of the oriented quad covering a thick line
   *
   * Uses square (extended) caps: both endpoints are pushed outward by
   * thickness / 2 along the line direction before being offset
   * perpendicularly. This is what lets several draw_line() calls meeting
   * at a right angle (e.g. a rectangle outline) close without corner gaps.
   *
   * @param p1 first endpoint
   * @param p2 second endpoint
   * @param thickness line thickness in pixels
   * @return the 4 corners, in (p1-side left, p1-side right, p2-side right, p2-side left) order,
   *         i.e. matching the {0,1,2,2,3,0} winding used for quad index buffers elsewhere.
   */
  static std::array<glm::vec2, 4> compute_line_quad(const Point& p1, const Point& p2, float thickness);

  /**
   * @brief compute evenly-spaced points on a circle circumference
   * @param center center point in pixel coordinates
   * @param radius radius in pixels
   * @return list of points on the circumference, in counter-clockwise order
   */
  static std::vector<glm::vec2> compute_circle_points(const Point& center, int radius);
};

using RendererPtr = std::unique_ptr<Renderer>;

}
