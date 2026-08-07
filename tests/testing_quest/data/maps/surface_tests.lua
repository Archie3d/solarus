local map = ...

-- Test for sol.surface.get_pixels().
local function test_get_pixels()
  local surface = sol.surface.create(16, 16)
  surface:fill_color({128, 64, 0, 255})

  local pixels = surface:get_pixels()
  assert_equal(#pixels, 16 * 16 * 4)
  local r, g, b, a = pixels:byte(1, 4)
  assert_equal(r, 128)
  assert_equal(g, 64)
  assert_equal(b, 0)
  assert_equal(a, 255)
end

-- Test for sol.surface.set_pixels().
local function test_set_pixels()

  local surface = sol.surface.create(16, 16)
  surface:fill_color({255, 64, 0, 255})

  local pixels = surface:get_pixels()
  surface:set_pixels(pixels:reverse())
  pixels = surface:get_pixels()
  assert_equal(#pixels, 16 * 16 * 4)
  local r, g, b, a = pixels:byte(1, 4)
  assert_equal(r, 255)
  assert_equal(g, 0)
  assert_equal(b, 64)
  assert_equal(a, 255)
end

-- Test for sol.surface.draw_line().
local function test_draw_line()
  local surface = sol.surface.create(16, 16)
  surface:fill_color({0, 0, 0, 255})
  -- Thick horizontal line through row 8, well clear of any pixel-edge
  -- rounding ambiguity so the assertions below are unambiguous.
  surface:draw_line(0, 8, 15, 8, {255, 0, 0, 255}, 4)

  local pixels = surface:get_pixels()

  -- Pixel (0, 8): inside the line.
  local r, g, b, a = pixels:byte(513, 516)
  assert_equal(r, 255)
  assert_equal(g, 0)
  assert_equal(b, 0)
  assert_equal(a, 255)

  -- Pixel (0, 0): far from the line, should be untouched.
  r, g, b, a = pixels:byte(1, 4)
  assert_equal(r, 0)
  assert_equal(g, 0)
  assert_equal(b, 0)
  assert_equal(a, 255)
end

-- Test for sol.surface.draw_rectangle().
local function test_draw_rectangle()
  -- 1) Filled rectangle: every pixel inside should be colored.
  local surface = sol.surface.create(16, 16)
  surface:fill_color({0, 0, 0, 255})
  surface:draw_rectangle(2, 2, 8, 8, {0, 255, 0, 255}, 1, true)

  local pixels = surface:get_pixels()

  -- Pixel (4, 4): inside the filled rect.
  local offset = (4 * 16 + 4) * 4 + 1
  local r, g, b, a = pixels:byte(offset, offset + 3)
  assert_equal(r, 0)
  assert_equal(g, 255)
  assert_equal(b, 0)
  assert_equal(a, 255)

  -- Pixel (0, 0): outside the rect, must stay black.
  r, g, b, a = pixels:byte(1, 4)
  assert_equal(r, 0)
  assert_equal(g, 0)
  assert_equal(b, 0)
  assert_equal(a, 255)

  -- 2) Outline rectangle with thickness=4: a pixel well inside the stroke
  --    should be colored, and the interior center should remain black.
  local surface2 = sol.surface.create(32, 32)
  surface2:fill_color({0, 0, 0, 255})
  -- Rectangle at (4,4) size 24x24, outline thickness 4.
  surface2:draw_rectangle(4, 4, 24, 24, {255, 0, 0, 255}, 4, false)

  pixels = surface2:get_pixels()

  -- Pixel (16, 4): center of the top stroke — well inside the 4px band.
  offset = (4 * 32 + 16) * 4 + 1
  r, g, b, a = pixels:byte(offset, offset + 3)
  assert_equal(r, 255)
  assert_equal(g, 0)
  assert_equal(b, 0)
  assert_equal(a, 255)

  -- Pixel (16, 16): center of the rect interior, must stay black.
  offset = (16 * 32 + 16) * 4 + 1
  r, g, b, a = pixels:byte(offset, offset + 3)
  assert_equal(r, 0)
  assert_equal(g, 0)
  assert_equal(b, 0)
  assert_equal(a, 255)
end

-- Test for sol.surface.draw_circle().
local function test_draw_circle()
  -- 1) Filled circle: center pixel must be colored.
  local surface = sol.surface.create(32, 32)
  surface:fill_color({0, 0, 0, 255})
  surface:draw_circle(16, 16, 8, {0, 0, 255, 255}, 1, true)

  local pixels = surface:get_pixels()

  -- Pixel (16, 16): center of the filled circle.
  local offset = (16 * 32 + 16) * 4 + 1
  local r, g, b, a = pixels:byte(offset, offset + 3)
  assert_equal(r, 0)
  assert_equal(g, 0)
  assert_equal(b, 255)
  assert_equal(a, 255)

  -- Pixel (0, 0): outside the circle, must stay black.
  r, g, b, a = pixels:byte(1, 4)
  assert_equal(r, 0)
  assert_equal(g, 0)
  assert_equal(b, 0)
  assert_equal(a, 255)

  -- 2) Outline circle with thickness=4: a pixel on the right stroke must be
  --    colored, and the center must stay black.
  local surface2 = sol.surface.create(64, 64)
  surface2:fill_color({0, 0, 0, 255})
  -- Circle centered at (32,32), radius 20, outline thickness 4.
  surface2:draw_circle(32, 32, 20, {255, 0, 0, 255}, 4, false)

  pixels = surface2:get_pixels()

  -- Pixel (52, 32): rightmost point of the circumference (32 + 20 = 52),
  --                 well inside the 4px stroke.
  offset = (32 * 64 + 52) * 4 + 1
  r, g, b, a = pixels:byte(offset, offset + 3)
  assert_equal(r, 255)
  assert_equal(g, 0)
  assert_equal(b, 0)
  assert_equal(a, 255)

  -- Pixel (32, 32): center of the circle, must stay black.
  offset = (32 * 64 + 32) * 4 + 1
  r, g, b, a = pixels:byte(offset, offset + 3)
  assert_equal(r, 0)
  assert_equal(g, 0)
  assert_equal(b, 0)
  assert_equal(a, 255)
end

test_get_pixels()
test_set_pixels()
test_draw_line()
test_draw_rectangle()
test_draw_circle()

sol.main.exit()
