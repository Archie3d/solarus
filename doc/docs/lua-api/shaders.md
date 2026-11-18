# Shaders

This module provides a datatype `shader` that represents an OpenGL or OpenGL ES shader program.

## Overview

Shaders allow you to modify the video rendering of the window or of drawable objects like sprites, surfaces and text surfaces. For example, shaders can be used to apply a smoothing filter or to make some advanced visual effects to a sprite, to a surface or to the whole window.

Shaders are programs executed by the GPU during a rendering pass. They are written in a shading language: **GLSL** or **GLSL ES** in the case of Solarus.

A shader program, represented by the `shader` Solarus datatype, is composed of a **_vertex shader_** and a **_fragment shader_** (also called _pixel shader_).

1. At every rendering frame, the **_vertex shader_** is called for each of the four corners of the input texture. If no vertex shader is defined in your shader program, then a default one is used.

2. The **_fragment shader_** is then called for each pixel of the texture. If no fragment shader is defined in your shader program, then a default one that keeps pixels unchanged is used.

The rest of this documentation page explains how to use shaders with the Solarus Lua API. We assume that you have some basic knowledge of shaders and GLSL or GLSL ES. See [the documentation of OpenGL and OpenGL ES](https://registry.khronos.org/OpenGL-Refpages) for more information about shaders and shading languages.

Solarus compiles them at runtime when you create them with [`sol.shader.create()`](#solshadercreateshader_id-solshadercreateproperties). You can either apply a shader to the whole window with [`sol.video.set_shader()`](./video.md#solvideoset_shadershader), or to an individual surface, text surface or sprite with [`drawable:set_shader()`](./drawable-objects/index.md#drawableset_shadershader).

### Current Window Shader

During the execution, a shader may be applied to the rendering of the whole window. Use [`sol.video.get_shader()`](./video.md#solvideoget_shader) and [`sol.video.set_shader()`](./video.md#solvideoset_shadershader) to control this.

This defines how the quest surface (whose size is [`sol.video.get_quest_size()`](./video.md#solvideoget_quest_size)) is drawn and scaled to fit to the window, which may be bigger. Thus, by default, the fragment shader works on an output texture of the size of the window. This can be changed using [`shader:set_scaling_factor()`](#shaderset_scaling_factorscaling_factor).

### Shaders on Drawable Objects

Shaders can also alter how [drawable objects](./drawable-objects/index.md) are rendered on the screen, using [`drawable:set_shader()`](./drawable-objects/index.md#drawableset_shadershader). In other words, you can apply a shader to any [surface](./drawable-objects/surface.md), [text surface](./drawable-objects/text-surface.md) or [sprite](./drawable-objects/sprite.md).

For example, if you want to apply a shader to the map surface without affecting what is displayed above, like the HUD elements or the dialog box, you can apply the shader to the [camera](./map-entities/camera.md)'s surface, with `map:get_camera():get_surface():set_shader(my_shader)`.

### Built-In Attributes, Uniforms and Varyings

Additionally to the modern OpenGL or OpenGL ES built-in variables, Solarus automatically passes some additional useful variables to your shaders. Solarus built-in variables are always prefixed with `"sol_"`. Note that using the Lua API described below, you can also pass your own variables.

Built-in variables only receive a value if you declare them in your shader, with the exact name and type given below. Declare them with the types listed here.

#### Vertex attributes

In a vertex shader, the following three attributes are automatically passed as input. They are different for each of the four vertices of the quad being drawn.

`attribute vec2 sol_vertex`
: Position of the current vertex, in pixels, in the coordinate space of the destination surface (2D, floating point). You normally don't use it directly: multiply it by [`sol_mvp_matrix`](#uniforms) to get the final `gl_Position`. This is the equivalent of the `gl_Vertex` of old GLSL versions, which is no longer available in modern GLSL.

`attribute vec2 sol_tex_coord`
: Texture coordinates of the current vertex, in pixels of the input texture (not normalized). Multiply them by `sol_uv_matrix` to get normalized coordinates between `0.0` and `1.0`. This is the equivalent of `gl_MultiTexCoord0` of old GLSL versions.

`attribute vec4 sol_color`
: Color of the current vertex, as four floating point components between `0.0` and `1.0`. It includes the opacity of the object being drawn in its alpha component.

In GLSL 1.30 and above, and in GLSL ES 3.00 and above, the `attribute` keyword is replaced by `in`.

#### Varyings

Varyings are values written by the vertex shader and then interpolated for each pixel before being read by the fragment shader. Solarus does not set them itself: the default vertex shader writes them, and the default fragment shader and all the shaders bundled with Solarus read them. Their names and types below are just a convention, but if you write your own vertex shader and want to keep using the same fragment shader, you should follow it.

`varying vec2 sol_vtex_coord`
: Texture coordinates of the current pixel, to be used with `texture2D()` or `texture()` to read `sol_texture`. These coordinates are **normalized**: they are between `0.0` and `1.0` (not in pixels). `(0.0, 0.0)` is the top-left corner of the input texture and `(1.0, 1.0)` is the bottom-right corner. To get a position in pixels, multiply them by [`sol_input_size`](#uniforms). The default vertex shader computes this value as `(sol_uv_matrix * vec3(sol_tex_coord, 1.0)).xy`.

`varying vec4 sol_vcolor`
: Color of the current pixel, interpolated from the `sol_color` vertex attribute. The default fragment shader multiplies the texture color by this value. Components are between `0.0` and `1.0`. The alpha component contains the opacity of the object being drawn, see [`sol_opacity`](#uniforms).

In GLSL 1.30 and above, and in GLSL ES 3.00 and above, the `varying` keyword is replaced by `out` in the vertex shader and `in` in the fragment shader. See the [portability](#portability) section for a way to write shaders that work in both cases.

#### Uniforms

The following uniforms are automatically passed as input if they are declared in a vertex shader or in a fragment shader. They have the same value for all the vertices and pixels of a rendering pass.

`uniform mat4 sol_mvp_matrix`
: Model-view-projection matrix. It transforms a position in pixels of the destination surface (`sol_vertex`) into the clip space coordinates expected by `gl_Position`. The typical use is `gl_Position = sol_mvp_matrix * vec4(sol_vertex, 0.0, 1.0);`. This matrix replaces `gl_ModelViewProjectionMatrix`, which no longer exists since GLSL 1.40 (and in GLSL ES 3.00): in modern OpenGL, you have to provide this matrix yourself, which Solarus does for you. See the [OpenGL Wiki](https://www.khronos.org/opengl/wiki/Vertex_Transformation) for an explanation of the transformations involved.

`uniform mat3 sol_uv_matrix`
: Texture transform matrix. It converts texture coordinates in pixels (`sol_tex_coord`) into normalized texture coordinates between `0.0` and `1.0` that can be used to sample `sol_texture`. It takes into account the size of the texture and how it is stored on the GPU. As the matrix is `mat3`, use it with a homogeneous 2D vector: `(sol_uv_matrix * vec3(sol_tex_coord, 1.0)).xy`. It has no direct equivalent in the old fixed-function pipeline, where the closest thing was the texture matrix `gl_TextureMatrix[0]`.

`uniform sampler2D sol_texture`
: The input texture to render, that is, the surface, text surface, sprite frame or window content the shader is applied to.

`uniform vec2 sol_input_size`
: Size in pixels of the input texture `sol_texture`, before any scaling. Both components are floating point values (that happen to be whole numbers). When the shader is applied to the window, this is the size of the quest surface, equal to [`sol.video.get_quest_size()`](./video.md#solvideoget_quest_size). When the shader is applied to a drawable object, this is the size of the input texture that Solarus uses to render that object.

`uniform vec2 sol_output_size`
: Size in pixels of the destination being drawn to, as a `vec2` of floating point values. When the shader is applied to the window, this is the size of the output area, including the black bars if any: in windowed mode, equal to [`sol.video.get_window_size()`](./video.md#solvideoget_window_size), and in fullscreen mode, equal to the screen resolution. When the shader is applied to a drawable object, this is the size of the render target that the object is drawn on.

`uniform int sol_time`
: Simulated time elapsed since Solarus was started, in milliseconds. Equal to [`sol.main.get_elapsed_time()`](./general-features.md#solmainget_elapsed_time). This is an integer, so you need to convert it to a float before doing most computations, for example `float(sol_time) / 1000.0` to get seconds. As it is a 32-bit signed integer, it wraps around after about 24 days, and on GLSL ES the precision of `int` may be lower than that.

`uniform float sol_opacity`
: Opacity of the object the shader is applied to, between `0.0` (transparent) and `1.0` (opaque). Always `1.0` if the shader is applied to the window. This uniform is only set when Solarus falls back to the legacy SDL renderer. With the normal OpenGL renderer, the opacity is already included in the alpha component of `sol_vcolor`, so you should multiply your output color by `sol_vcolor` (as the default fragment shader does) instead of relying on this uniform.

Solarus also sets the uniforms `sol_vcolor_only` and `sol_alpha_mult` (both `bool`) for its own default fragment shader, which uses them to draw plain colored shapes and to handle premultiplied alpha. They are internal: your shaders can safely ignore them.

#### Summary

| Name | Type | Kind | Available in | Unit or range |
| ---- | ---- | ---- | ------------ | ------------- |
| `sol_vertex` | `vec2` | attribute | vertex shader | pixels of the destination |
| `sol_tex_coord` | `vec2` | attribute | vertex shader | pixels of the input texture |
| `sol_color` | `vec4` | attribute | vertex shader | components between `0.0` and `1.0` |
| `sol_vtex_coord` | `vec2` | varying | both (written by the vertex shader) | normalized, `0.0` to `1.0` |
| `sol_vcolor` | `vec4` | varying | both (written by the vertex shader) | components between `0.0` and `1.0` |
| `sol_mvp_matrix` | `mat4` | uniform | both | pixels to clip space |
| `sol_uv_matrix` | `mat3` | uniform | both | texel pixels to normalized `0.0` to `1.0` |
| `sol_texture` | `sampler2D` | uniform | both | |
| `sol_input_size` | `vec2` | uniform | both | pixels (float) |
| `sol_output_size` | `vec2` | uniform | both | pixels (float) |
| `sol_time` | `int` | uniform | both | milliseconds |
| `sol_opacity` | `float` | uniform | both | `0.0` to `1.0` (SDL fallback renderer only) |

### Shader examples

The following examples are written to work on both GLSL (desktop) and GLSL ES (mobile and embedded). They don't use the `#version` directive: Solarus then adds one automatically that matches the OpenGL or OpenGL ES version in use. The `COMPAT_*` macros hide the differences between the old syntax (`attribute`, `varying`, `texture2D`, `gl_FragColor`) and the new one (`in`, `out`, `texture`, a user-defined output variable). See the [portability](#portability) section for more details.

Here is a shader program that does nothing special: it just scales the input texture to fit the window, just like when no shader is set. This is equivalent to what Solarus uses when you don't provide any vertex shader or fragment shader.

```glsl
// Vertex shader:
#if __VERSION__ >= 130
#define COMPAT_VARYING out
#define COMPAT_ATTRIBUTE in
#else
#define COMPAT_VARYING varying
#define COMPAT_ATTRIBUTE attribute
#endif

uniform mat4 sol_mvp_matrix;
uniform mat3 sol_uv_matrix;
COMPAT_ATTRIBUTE vec2 sol_vertex;
COMPAT_ATTRIBUTE vec2 sol_tex_coord;
COMPAT_ATTRIBUTE vec4 sol_color;

COMPAT_VARYING vec2 sol_vtex_coord;
COMPAT_VARYING vec4 sol_vcolor;

void main() {
  gl_Position = sol_mvp_matrix * vec4(sol_vertex, 0.0, 1.0);
  sol_vcolor = sol_color;
  sol_vtex_coord = (sol_uv_matrix * vec3(sol_tex_coord, 1.0)).xy;
}
```

```glsl
// Fragment shader:
#ifdef GL_ES
precision mediump float;
#endif

#if __VERSION__ >= 130
#define COMPAT_VARYING in
#define COMPAT_TEXTURE texture
out vec4 FragColor;
#else
#define COMPAT_VARYING varying
#define COMPAT_TEXTURE texture2D
#define FragColor gl_FragColor
#endif

uniform sampler2D sol_texture;
COMPAT_VARYING vec2 sol_vtex_coord;
COMPAT_VARYING vec4 sol_vcolor;

void main() {
  vec4 tex_color = COMPAT_TEXTURE(sol_texture, sol_vtex_coord);
  FragColor = tex_color * sol_vcolor;
}
```

Now, another example of a shader program that removes the red component of all pixels. It has no vertex shader, so the default one is used.

```glsl
// No vertex shader.

// Fragment shader:
#ifdef GL_ES
precision mediump float;
#endif

#if __VERSION__ >= 130
#define COMPAT_VARYING in
#define COMPAT_TEXTURE texture
out vec4 FragColor;
#else
#define COMPAT_VARYING varying
#define COMPAT_TEXTURE texture2D
#define FragColor gl_FragColor
#endif

uniform sampler2D sol_texture;
COMPAT_VARYING vec2 sol_vtex_coord;
COMPAT_VARYING vec4 sol_vcolor;

void main() {
  vec4 tex_color = COMPAT_TEXTURE(sol_texture, sol_vtex_coord);
  FragColor = tex_color * sol_vcolor * vec4(0.0, 1.0, 1.0, 1.0);
}
```

For comparison, here is the same fragment shader written only for desktop GLSL 1.30 and above, without any portability macro:

```glsl
// Fragment shader (desktop GLSL only):
#version 130

uniform sampler2D sol_texture;
in vec2 sol_vtex_coord;
in vec4 sol_vcolor;
out vec4 FragColor;

void main() {
  vec4 tex_color = texture(sol_texture, sol_vtex_coord);
  FragColor = tex_color * sol_vcolor * vec4(0.0, 1.0, 1.0, 1.0);
}
```

And here is the same fragment shader written only for GLSL ES 1.00, which uses the old syntax even though it is a recent language:

```glsl
// Fragment shader (GLSL ES 1.00 only):
#version 100
precision mediump float;

uniform sampler2D sol_texture;
varying vec2 sol_vtex_coord;
varying vec4 sol_vcolor;

void main() {
  vec4 tex_color = texture2D(sol_texture, sol_vtex_coord);
  gl_FragColor = tex_color * sol_vcolor * vec4(0.0, 1.0, 1.0, 1.0);
}
```

### Debugging shaders

There is no way to print values from a shader, since it runs on the GPU. Here are some tips:

- When a shader fails to compile or to link, the error log of the GLSL compiler is written to the Solarus log output. Start there if [`sol.shader.create()`](#solshadercreateshader_id-solshadercreateproperties) raises an error or if the shader does nothing. Error messages and accepted syntax depend on your graphics driver, so a shader that works on your machine may fail on another one.
- The classic way to inspect a value is to display it as a color. For example, `FragColor = vec4(sol_vtex_coord, 0.0, 1.0);` shows the normalized texture coordinates as a red-green gradient, and `FragColor = vec4(vec3(mod(float(sol_time), 1000.0) / 1000.0), 1.0);` shows a value that evolves over time.
- Remember that most values are floating point and normalized. For example, to work in pixels, multiply `sol_vtex_coord` by `sol_input_size`.
- [`sol.shader.get_opengl_version()`](#solshaderget_opengl_version) and [`sol.shader.get_shading_language_version()`](#solshaderget_shading_language_version) tell you which versions are really in use, so that you can find out which syntax is supported.
- A uniform that you set with [`shader:set_uniform()`](#shaderset_uniformuniform_name-value) is silently ignored if the shader has no uniform of that name (for example because the compiler optimized it away because it is unused, or because of a typo).

### Portability

The exact supported shader language depends on the OpenGL or OpenGL ES version Solarus is compiled with on every platform. Typically, on desktop platforms, Solarus is compiled with OpenGL support and the shader language used is some version of GLSL. On mobile platforms, OpenGL ES and GLSL ES are normally used instead.

If your shader source code does not contain a `#version` directive, Solarus automatically adds one at the beginning, chosen from the OpenGL or OpenGL ES version in use:

| OpenGL version | Added directive | OpenGL ES version | Added directive |
| -------------- | --------------- | ----------------- | --------------- |
| 2.0 | `#version 110` | 2.0 | `#version 100` |
| 2.1 | `#version 120` | 3.0 | `#version 300 es` |
| 3.0 | `#version 130` | 3.1 | `#version 310 es` |
| 3.1 | `#version 140` | 3.2 | `#version 320 es` |
| 3.2 | `#version 150` | | |
| 3.3 and above | `#version 330`, `#version 400`, etc. | | |

The `__VERSION__` macro is then defined by the GLSL compiler (for example `130` or `300`), and `GL_ES` is defined in GLSL ES. This is what the `COMPAT_*` macros in the examples rely on. If you write the `#version` directive yourself, Solarus uses your source as is, so your shader is then restricted to the platforms that support this version. Be careful because GLSL and GLSL ES have their own history of version numbers.

For maximum portability, there are two possible approaches:

- Shaders can be written carefully to make sure that they work with both GLSL and GLSL ES. This requires using portability macros because there are some incompatibilities, as in the examples above. This is the approach that we use in all our shaders.

- Another solution is to load different shaders for GLSL and GLSL ES (but there will be some duplicated code). To do this, you can try to load a first shader, and in case of failure, catch the Lua error and try to load an alternative one. Or you can try to guess the correct one using [`sol.shader.get_opengl_version()`](#solshaderget_opengl_version) and/or [`sol.shader.get_shading_language_version()`](#solshaderget_shading_language_version).

In any case, the legacy OpenGL variables and attributes such as `gl_ModelViewProjectionMatrix` and `gl_Vertex` are not supported on modern platforms. You should therefore only use [Solarus built-in variables](#built-in-attributes-uniforms-and-varyings) plus your own ones.

## Functions of `sol.shader`

### `sol.shader.create(shader_id), sol.shader.create(properties)`

Loads and returns a shader program from a shader description file or from the given parameters. If the loading or the compilation of the shader program fails, a Lua error is raised.

| With a shader description file | With custom properties |
|------------------|------------------------------|
| <dl><dt>`shader_id` (string)</dt><dd>Id of the shader program to load (filename without extension, relative to the `shaders` directory).</dd></dl> | <dl><dt>`properties` (table)</dt><dd><p>Source and parameters of the shader program. Can have the following entries:</p><dl><dt>`vertex_source` (string, optional)</dt><dd>GLSL code of the vertex shader. No values means to use a default shader that does nothing special</dd><dt>`fragment_source` (string, optional)</dt><dd>GLSL code of the fragment shader. No values means to use a default shader that does nothing special.</dd><dt>`scaling_factor` (number, optional)</dt><dd>When the shader is applied to the whole window, indicates how much the input texture will be scaled by the shader. See [`shader:set_scaling_factor()`](#shaderset_scaling_factorscaling_factor) for more details.</dd></dl></dd></dl>|

Return value (shader)
: The shader program created.

!!! note "Note"
  
    Custom properties can be used for advanced purposes, but the normal way is to use the `shader_id` parameter, that is, to load a shader already described in a data file.

### `sol.shader.get_opengl_version()`

Returns the OpenGL or OpenGL ES version Solarus is being run with.

Return value (string)
: A string describing the OpenGL or OpenGL ES version.

### `sol.shader.get_shading_language_version()`

Returns the GLSL or GLSL ES format supported by the OpenGL or OpenGL ES version currently used.

Return value (string)
: A string describing the shading language version.

## Methods of the type shader

### `shader:get_id()`

Returns the id of this shader program.

Return value (string)
: Id of this shader program (filename without extension).

### `shader:get_vertex_file()`

Returns the name of the vertex shader file of this shader program.

Return value (string or `nil`)
: The vertex shader file name, relative to the `"shaders"` directory, or `nil` if no vertex shader file was set.

### `shader:get_vertex_source()`

Returns the vertex shader code of this shader program.

Return value (string)
: The vertex shader code. If no vertex shader was set, returns the default vertex shader code.

### `shader:get_fragment_file()`

Returns the name of the fragment shader file of this shader program.

Return value (string or `nil`)
: The fragment shader file name, relative to the `"shaders"` directory, or `nil` if no fragment shader file was set.

### `shader:get_fragment_source()`

Returns the fragment shader code of this shader program.

Return value (string)
: The fragment shader code. If no fragment shader was set, returns the default fragment shader code.

### `shader:get_scaling_factor()`

Returns the scaling factor of this shader. The scaling factor indicates how much the input texture will be scaled by the shader. See [`shader:set_scaling_factor()`](#shaderset_scaling_factorscaling_factor) for more details.

Return value (number or `nil`)
: The scaling factor. Returns `nil` if no scaling factor is set.

### `shader:set_scaling_factor(scaling_factor)`

Sets the scaling factor of this shader. The scaling factor indicates how much the input texture will be scaled by the shader when the shader is applied to the window.

This value only has an effect when the shader is applied to the window (with [`sol.video.set_shader()`](./video.md#solvideoset_shadershader)), and does nothing when the shader is applied to a drawable object (with [`drawable:set_shader()`](./drawable-objects/index.md#drawableset_shadershader)).

If no value is set (the default), then the output texture of the shader will directly have the size of the window. If a value is set, then the output texture of the shader will have the size of the input texture multiplied by this scaling factor (however, that output texture will then be scaled a second time to fit to the actual window). This is only useful for scaling shaders.

`scaling_factor` (number or `nil`)
: The scaling factor. A `nil` value means to set no scaling factor.

### `shader:set_uniform(uniform_name, value)`

Sets a uniform value to this shader.

Uniforms are input values to shader programs that are constant for all vertices and pixels during one rendering frame. Solarus automatically sets some uniform variables for you if you define them in the shader (see the [built-in variables](#built-in-attributes-uniforms-and-varyings) section above).

Use this function if you want to pass additional uniform values.

The type of the uniform in your shader source code will depend on the Lua type you pass here:

| Type                                     | In the shader, should be declared as |
| ---------------------------------------- | ------------------------------------ |
| `boolean`                                | `bool`                               |
| `number`                                 | `float`                              |
| Array of two `number`s                   | `vec2`                               |
| Array of three `number`s                 | `vec3`                               |
| Array of four `number`s                  | `vec4`                               |
| [surface](./drawable-objects/surface.md) | `sampler2D`                          |

If the shader has no uniform with the given name, then this method does nothing.

`uniform_name` (string)
: Name of the uniform in your shader program.

`value` (boolean or number or table or surface)
: The value to set. If it is a table, it should be an array of 2, 3 or 4 numbers.

!!! note "Note"

    If the value is a [surface](./drawable-objects/surface.md), it is passed by reference. This means that if you modify the surface later, the shader with automatically have its updated content.
