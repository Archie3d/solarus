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
#include <solarus/graphics/sdlrenderer/SDLRenderer.h>
#include <solarus/graphics/sdlrenderer/SDLSurfaceImpl.h>
#include <solarus/graphics/sdlrenderer/SDLShader.h>
#include <solarus/graphics/Video.h>
#include <solarus/graphics/Surface.h>
#include <solarus/core/Debug.h>
#include <solarus/core/Geometry.h>
#include <solarus/graphics/Shader.h>

#include <SDL_render.h>
#include <SDL_hints.h>

#include <cmath>
#include <vector>

namespace Solarus {

SDLRenderer* SDLRenderer::instance = nullptr;

void SDLRenderer::SurfaceDraw::draw(Surface& dst_surface, const Surface& src_surface, const DrawInfos& params) const {
  SDLRenderer::get().draw(dst_surface.get_impl(),src_surface.get_impl(),params);
}

SDLRenderer::SDLRenderer(SDL_Renderer* a_renderer, bool shaders) : renderer(a_renderer),
  shaders(shaders) {
  if(!renderer) {
    auto rgba_format = Video::get_pixel_format();
    software_screen.reset(SDL_CreateRGBSurface(
        0,
        320,
        240,
        32,
        rgba_format->Rmask,
        rgba_format->Gmask,
        rgba_format->Bmask,
        rgba_format->Amask
    ));
    renderer = SDL_CreateSoftwareRenderer(software_screen.get());

  }
  SOLARUS_REQUIRE(!instance, "Creating two SDL renderer");
  instance = this; //Set this renderer as the unique instance
}

RendererPtr SDLRenderer::create(SDL_Window* window, bool force_software) {
  if(!window) {
    //No window... asked for a software renderer
    return RendererPtr(new SDLRenderer(nullptr,false));
  }

  // Set OpenGL as the default renderer driver when available, to avoid using Direct3d.
  SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "opengl", SDL_HINT_DEFAULT);

  if(force_software) {
    SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE);
  }

  // Set the default OpenGL built-in shader (nearest).
  SDL_SetHint(SDL_HINT_RENDER_OPENGL_SHADERS, "1");

  SDL_Renderer* renderer = force_software ?
        nullptr :
        SDL_CreateRenderer(
          window,
          -1,
          SDL_RENDERER_ACCELERATED);
  if(not renderer) {
    renderer = SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
  }
  if(not renderer) {
    return nullptr;
  } else {
    //Init shaders
    bool shaders = not force_software and SDLShader::initialize();

    auto size = Video::get_quest_size();
    SDL_RenderSetLogicalSize(renderer,size.width,size.height);

    return RendererPtr(new SDLRenderer(renderer, shaders));
  }
}

SurfaceImplPtr SDLRenderer::create_texture(int width, int height, int /*margin*/) {
  auto simpl = new SDLSurfaceImpl(renderer,width,height);
  clear(*simpl);
  return SurfaceImplPtr(simpl);
}

SurfaceImplPtr SDLRenderer::create_texture(SDL_Surface_UniquePtr&& surface) {
  return SurfaceImplPtr(new SDLSurfaceImpl(renderer, std::move(surface)));
}

SurfaceImplPtr SDLRenderer::create_window_surface(SDL_Window* /*w*/, int width, int height) {
  return SurfaceImplPtr(new SDLSurfaceImpl(renderer, width, height, true));
}

ShaderPtr SDLRenderer::create_shader(const std::string& shader_id) {
  return std::make_shared<SDLShader>(shader_id);
}

ShaderPtr SDLRenderer::create_shader(const std::string& vertex_source, const std::string& fragment_source, double scaling_factor) {
  return std::make_shared<SDLShader>(
                     vertex_source,
                     fragment_source,
                     scaling_factor);
}

void SDLRenderer::set_render_target(SDL_Texture* target) {
  if(target != render_target || !valid_target) {
    SDL_SetRenderTarget(renderer, target);
    render_target=target;
    valid_target = true;
  }
}

void SDLRenderer::draw(SurfaceImpl& dst, const SurfaceImpl& src, const DrawInfos& infos) {
  SDLSurfaceImpl& sdst = dst.as<SDLSurfaceImpl>().targetable();
  const SDLSurfaceImpl& ssrc = src.as<SDLSurfaceImpl>();

  set_render_target(sdst.get_texture());
  Rectangle dst_rect = infos.dst_rectangle();

  // Apply the destination surface's view transform (camera offset) and
  // viewport. The offset is necessary for the camera to track entities
  // properly. The viewport is a sub-rectangle of the surface set by
  // Surface::set_viewport() (used by scrolling transitions, see
  // TransitionScrolling::draw()): without taking its real pixel position
  // into account here, content drawn in viewport-local coordinates ends up
  // centered on the whole destination surface instead of landing at the
  // viewport's actual on-screen position (issue #2062). When there is no
  // viewport (the common case), it covers the whole surface and this
  // reduces to the plain camera offset below.
  const View& view = dst.get_view();
  const FRectangle& viewport = view.get_viewport();
  float viewport_left = viewport.left * dst.get_width();
  float viewport_top = viewport.top * dst.get_height();
  float viewport_width = viewport.width * dst.get_width();
  float viewport_height = viewport.height * dst.get_height();
  glm::vec2 view_center = view.get_center();
  int view_offset_x = static_cast<int>(view_center.x - viewport_width / 2 - viewport_left);
  int view_offset_y = static_cast<int>(view_center.y - viewport_height / 2 - viewport_top);
  dst_rect.add_x(-view_offset_x);
  dst_rect.add_y(-view_offset_y);

  if(!ssrc.get_texture()) {
    Debug::error("Could not draw screen on another surface");
  }

  SDL_BlendMode mode = make_sdl_blend_mode(dst,src,infos.blend_mode);
  SOLARUS_CHECK_SDL_HIGHER(SDL_SetTextureBlendMode(ssrc.get_texture(),mode),-1);
  SOLARUS_CHECK_SDL(SDL_SetTextureAlphaMod(ssrc.get_texture(),infos.opacity));
  if(infos.should_use_ex()) {
    SDL_Point origin= infos.sdl_origin();
    // infos.rotation is in radians, counter-clockwise (the Drawable
    // convention), but SDL_RenderCopyEx() expects degrees, clockwise.
    const double angle_degrees = -infos.rotation * 180.0 / Geometry::PI;
    SOLARUS_CHECK_SDL(SDL_RenderCopyEx(renderer,ssrc.get_texture(),infos.region,dst_rect,angle_degrees,&origin,infos.flips()));
  } else {
    SOLARUS_CHECK_SDL(SDL_RenderCopy(renderer,ssrc.get_texture(),infos.region,dst_rect));
  }
  sdst.surface_dirty = true;
}

void SDLRenderer::clear(SurfaceImpl& dst) {
  SDLSurfaceImpl& sdst = dst.as<SDLSurfaceImpl>().targetable();
  set_render_target(sdst.get_texture());

  SOLARUS_CHECK_SDL(SDL_SetRenderDrawColor(renderer,0,0,0,0));
  if(sdst.get_texture()) { //texture can be nullptr in case of the screen
    SOLARUS_CHECK_SDL(SDL_SetTextureBlendMode(sdst.get_texture(),SDL_BLENDMODE_BLEND));
  }
  SOLARUS_CHECK_SDL(SDL_RenderClear(renderer));

  sdst.surface_dirty = true;
}

void SDLRenderer::fill(SurfaceImpl& dst, const Color& color, const Rectangle& where, BlendMode mode) {
  SDLSurfaceImpl& sdst = dst.as<SDLSurfaceImpl>().targetable();
  set_render_target(sdst.get_texture());

  Uint8 r,g,b,a;
  color.get_components(r,g,b,a);
  SOLARUS_CHECK_SDL(SDL_SetRenderDrawColor(renderer,r,g,b,a));
  SOLARUS_CHECK_SDL(SDL_SetRenderDrawBlendMode(renderer,make_sdl_blend_mode(mode)));
  SOLARUS_CHECK_SDL(SDL_RenderFillRect(renderer,where));

  sdst.surface_dirty = true;
}

void SDLRenderer::draw_line(SurfaceImpl& dst, const Point& p1, const Point& p2, float thickness, const Color& color, BlendMode mode) {
  SDLSurfaceImpl& sdst = dst.as<SDLSurfaceImpl>().targetable();
  set_render_target(sdst.get_texture());

  const std::array<glm::vec2, 4> corners = compute_line_quad(p1, p2, thickness);

  Uint8 r,g,b,a;
  color.get_components(r,g,b,a);
  const SDL_Color sdl_color{r,g,b,a};

  SDL_Vertex verts[4];
  for (int i = 0; i < 4; ++i) {
    verts[i].position = SDL_FPoint{corners[i].x, corners[i].y};
    verts[i].color = sdl_color;
    verts[i].tex_coord = SDL_FPoint{0.0f, 0.0f};
  }
  static const int indices[6] = {0, 1, 2, 2, 3, 0};

  SOLARUS_CHECK_SDL(SDL_SetRenderDrawBlendMode(renderer,make_sdl_blend_mode(mode)));
  SOLARUS_CHECK_SDL(SDL_RenderGeometry(renderer, nullptr, verts, 4, indices, 6));

  sdst.surface_dirty = true;
}

void SDLRenderer::draw_circle(SurfaceImpl& dst, const Point& center, int radius, float thickness, const Color& color, bool filled, BlendMode mode) {
  SDLSurfaceImpl& sdst = dst.as<SDLSurfaceImpl>().targetable();
  set_render_target(sdst.get_texture());

  SOLARUS_CHECK_SDL(SDL_SetRenderDrawBlendMode(renderer, make_sdl_blend_mode(mode)));

  const std::vector<glm::vec2> pts = compute_circle_points(center, radius);
  const int n = static_cast<int>(pts.size());

  Uint8 r, g, b, a;
  color.get_components(r, g, b, a);
  const SDL_Color sdl_color{r, g, b, a};

  if (filled) {
    // Triangle fan from center to each pair of adjacent circumference points.
    std::vector<SDL_Vertex> verts;
    std::vector<int> indices;
    verts.reserve(1 + n);
    indices.reserve(n * 3);

    SDL_Vertex cv;
    cv.position = SDL_FPoint{static_cast<float>(center.x), static_cast<float>(center.y)};
    cv.color = sdl_color;
    cv.tex_coord = SDL_FPoint{0.0f, 0.0f};
    verts.push_back(cv);

    for (int i = 0; i < n; ++i) {
      SDL_Vertex v;
      v.position = SDL_FPoint{pts[i].x, pts[i].y};
      v.color = sdl_color;
      v.tex_coord = SDL_FPoint{0.0f, 0.0f};
      verts.push_back(v);
    }

    for (int i = 0; i < n; ++i) {
      indices.push_back(0);
      indices.push_back(1 + i);
      indices.push_back(1 + (i + 1) % n);
    }

    SOLARUS_CHECK_SDL(SDL_RenderGeometry(renderer, nullptr,
        verts.data(), static_cast<int>(verts.size()),
        indices.data(), static_cast<int>(indices.size())));
  } else {
    // Outline: draw thick line segments between adjacent circumference points.
    for (int i = 0; i < n; ++i) {
      const glm::vec2& pa = pts[i];
      const glm::vec2& pb = pts[(i + 1) % n];

      const Point p1(static_cast<int>(std::round(pa.x)), static_cast<int>(std::round(pa.y)));
      const Point p2(static_cast<int>(std::round(pb.x)), static_cast<int>(std::round(pb.y)));

      const std::array<glm::vec2, 4> corners = compute_line_quad(p1, p2, thickness);
      SDL_Vertex verts[4];
      for (int j = 0; j < 4; ++j) {
        verts[j].position = SDL_FPoint{corners[j].x, corners[j].y};
        verts[j].color = sdl_color;
        verts[j].tex_coord = SDL_FPoint{0.0f, 0.0f};
      }
      static const int quad_indices[6] = {0, 1, 2, 2, 3, 0};
      SOLARUS_CHECK_SDL(SDL_RenderGeometry(renderer, nullptr, verts, 4, quad_indices, 6));
    }
  }

  sdst.surface_dirty = true;
}

void SDLRenderer::notify_target_changed(const SurfaceImpl& /*surf*/) {

}

void SDLRenderer::invalidate(const SurfaceImpl& surf) {
  const auto& ssurf = surf.as<SDLSurfaceImpl>();

  if(render_target == ssurf.get_texture()) {
    valid_target = false;
  }
}

void SDLRenderer::bind_as_gl_target(SurfaceImpl &surf) {
  SDL_GL_BindTexture(surf.as<SDLSurfaceImpl>().get_texture(),nullptr,nullptr);
}

void SDLRenderer::bind_as_gl_texture(const SurfaceImpl& surf) {
  set_render_target(surf.as<SDLSurfaceImpl>().get_texture());
}

std::string SDLRenderer::get_name() const {
  SDL_RendererInfo renderer_info;
  SDL_GetRendererInfo(renderer, &renderer_info);
  return std::string("SDLRenderer : ") + renderer_info.name;
}

void SDLRenderer::present(SDL_Window* /*window*/) {
  SDL_RenderPresent(renderer);
}

void SDLRenderer::on_window_size_changed(const Rectangle& viewport) {
  SDL_RenderSetViewport(renderer,viewport);
}

/**
 * @brief compute sdl blendmode to use when writing a surface onto another
 * @param dst_surface written to surface
 * @param src_surface read from surface
 * @param blend_mode  solarus blend mode
 * @return a sdl blendmode taking premultiply into account
 */
SDL_BlendMode SDLRenderer::make_sdl_blend_mode(const SurfaceImpl& dst_surface, const SurfaceImpl& src_surface, BlendMode blend_mode) {
  if(dst_surface.is_premultiplied()) { //TODO refactor this a bit
    switch(blend_mode) {
      case BlendMode::NONE:
        return SDL_BLENDMODE_NONE;
      case BlendMode::MULTIPLY:
        return SDL_BLENDMODE_MOD;
      case BlendMode::ADD:
        return SDL_BLENDMODE_ADD;
      case BlendMode::BLEND:
        return SDL_ComposeCustomBlendMode(
              SDL_BLENDFACTOR_SRC_ALPHA,
              SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
              SDL_BLENDOPERATION_ADD,
              SDL_BLENDFACTOR_ONE,
              SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
              SDL_BLENDOPERATION_ADD);
    }
  } else {
    //Straight destination
    if(src_surface.is_premultiplied() && blend_mode == BlendMode::BLEND)
      return SDL_ComposeCustomBlendMode(
            SDL_BLENDFACTOR_ONE,
            SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            SDL_BLENDOPERATION_ADD,
            SDL_BLENDFACTOR_ONE,
            SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            SDL_BLENDOPERATION_ADD);
    switch(blend_mode) { //TODO check other modes
      case BlendMode::NONE:
        return SDL_BLENDMODE_NONE;
      case BlendMode::MULTIPLY:
        return SDL_BLENDMODE_MOD;
      case BlendMode::ADD:
        return SDL_BLENDMODE_ADD;
      case BlendMode::BLEND:
        return SDL_BLENDMODE_BLEND;
    }
  }
  return SDL_BLENDMODE_BLEND;
}

SDL_BlendMode SDLRenderer::make_sdl_blend_mode(BlendMode blend_mode) {
  switch (blend_mode) {
  case BlendMode::ADD:
    return SDL_BLENDMODE_ADD;
  case BlendMode::MULTIPLY:
    return SDL_BLENDMODE_MOD;
  case BlendMode::BLEND:
    return SDL_BLENDMODE_BLEND;
  case BlendMode::NONE:
    return SDL_BLENDMODE_NONE;
  }
  return SDL_BLENDMODE_BLEND;
}

SDLRenderer::~SDLRenderer() {
  SDL_DestroyRenderer(renderer);
}

}
