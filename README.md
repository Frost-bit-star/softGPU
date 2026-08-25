# SoftGPU

![Build & Render Video](https://github.com/Frost-bit-star/softGPU/actions/workflows/build.yml/badge.svg)

A CPU-based software GPU renderer. No GPU, no Vulkan, no OpenGL — pure C on CPU cores.

Describes scenes in JSON, renders them through a Vulkan-like command buffer pipeline with multi-threaded tile-based rasterization, and outputs PNG images or MJPEG video.

![preview](video/preview.gif)

## Build

```bash
make
```

Requires: `gcc`, `make`, `pthread`, `libm` (standard on Linux/Termux).

## Usage

```bash
# Render a single image
./softgpu render scene.json -o output.png

# Render animation frames
./softgpu render scene.json -o frames/frame_%04d.png --frames 120

# List available shaders
./softgpu --shaders
```

## Scene Format

Scenes are plain JSON — easy for AI or humans to write:

```json
{
  "width": 800,
  "height": 600,
  "frames": 1,
  "clear_color": [26, 26, 46, 255],
  "commands": [
    {"type": "clear", "color": [0, 0, 0, 255]},
    {"type": "shader", "name": "plasma"},
    {"type": "draw_rect", "x": 100, "y": 80, "w": 200, "h": 100, "color": [255, 0, 0, 255]},
    {"type": "draw_line", "points": [[100,100],[500,400]], "color": "#FFFFFF", "width": 2.0},
    {"type": "draw_polygon", "points": [[400,100],[300,300],[500,300]], "color": "#FF0000"},
    {
      "type": "triangles",
      "vertices": [
        {"pos": [400, 100, 0], "color": [255, 0, 0, 255]},
        {"pos": [200, 400, 0], "color": [0, 255, 0, 255]},
        {"pos": [600, 400, 0], "color": [0, 0, 255, 255]}
      ],
      "indices": [0, 1, 2]
    },
    {"type": "text", "text": "Hello", "x": 50, "y": 50, "scale": 3, "color": [255, 255, 255, 255]}
  ]
}
```

## Built-in Shaders

| Shader | Description |
|--------|-------------|
| `solid` | Solid color |
| `gradient` | Horizontal gradient, animates with frame |
| `checker` | Checkerboard pattern |
| `plasma` | Animated plasma effect |
| `radial` | Radial gradient from center |
| `mandelbrot` | Animated Mandelbrot fractal zoom |
| `fire` | Animated fire effect |
| `rainbow` | Animated rainbow spectrum |

## Architecture

```
CLI (main.c)
  -> JSON parser (json_parser.c)       zero-dependency recursive descent
  -> Command buffer (command.c)        Vulkan-like command recording
  -> Device (device.c)                 state management, execution dispatch
  -> Pipeline (pipeline.c)             vertex + fragment shader binding
  -> Rasterizer (rasterizer.c)         threaded tile-based triangle rasterization
  -> Shader interp (shader_interp.c)   built-in CPU fragment shaders
  -> Framebuffer (framebuffer.c)       RGBA8888 + Z-buffer + PNG writer
  -> Thread pool (threadpool.c)        POSIX threads, lock-free job queue
```

## Project Structure

```
include/       headers (sg_*.h)
src/            C source files
video/          explainer slides + assembly scripts
  *.json        scene definitions (AI-generated)
  frames/       rendered PNGs (gitignored)
  make_video.py MJPEG AVI assembler
  make_preview_gif.py  preview GIF generator
```

## Output

- Images: hand-rolled PNG (stored deflate, no libpng dependency)
- Video: MJPEG AVI via Python (PIL), no ffmpeg required
