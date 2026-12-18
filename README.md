# Terminal Rasterizer (CPU)

A 3D software rasterizer written in C++17 that renders into your terminal. There is no GPU and no graphics library: the whole pipeline (scene graph, camera, projection, triangle rasterization, depth buffering, 4x multisampling) runs on the CPU, and every frame is drawn as 24-bit-color text.

![A colored cube rotating in the terminal](docs/demo.gif)

## Features

- Full transform pipeline from scratch: model -> world (scene graph with dirty-flag propagation) -> view (camera) -> perspective projection -> perspective divide -> viewport.
- Edge-function triangle rasterizer with a per-sample depth buffer and barycentric interpolation of vertex attributes (a generic `InterpolateAttribute`, used for depth and color).
- 4x MSAA. Sample positions are generated from a bit-reversed (van der Corput) sequence, giving an N-rooks pattern for any power-of-two sample count. Samples are resolved per pixel: color is averaged over covered samples, and alpha is averaged over all samples, so partially covered edge pixels come out lighter.
- Text output: each pixel becomes one character in its 24-bit ANSI color. The character is chosen from a 16-step ramp by alpha. The ramp was picked by measuring the ink coverage and centering of every glyph in the font I use, so brightness steps are even.
- One write per frame. The frame is built into a single string and sent with one `fwrite`, with rows positioned explicitly using cursor escapes.
- Math library: vectors, 3x3/4x4 matrices, quaternions and Euler angles, with matrix inverses. Everything is hand-written and unit tested.
- Live performance panel in the bottom-right corner: FPS and per-stage timings (transform / rasterize / output), triangle count and resolution.
- Frame pacing with recovery after a stall, and animation driven by delta time with an adjustable time scale.

## Build and run

Requirements: a C++17 compiler (`g++`), `make`, ncurses development files, and [GoogleTest](https://github.com/google/googletest) for the tests.

```sh
make            # build ./terminal-rasterizer
make run        # build and run (Ctrl-C to quit)
make test       # build and run the unit tests (no terminal or ncurses needed)
make clean
```

Package names: Arch `ncurses gtest`, Debian/Ubuntu `libncurses-dev libgtest-dev`.

Terminal requirements. A truecolor terminal with UTF-8 support. The camera assumes square character cells, so use a font with a 1:1 cell shape for the correct aspect ratio. I use *Square*, which is included in [`assets/fonts/`](assets/fonts/) (see [Credits](#credits)); install it in your terminal to match the demo. With a normal 1:2 font the cube will look stretched.

The program refuses to start if the terminal size can't be read, for example when output is piped.

## How a frame is drawn

```
Scene graph --> Camera --> frame()                      src/pipeline.cpp
 (objects,      (view,      model * view * projection per object, perspective divide
  triangles)    projection)        |
                                   v
                            Rasterizer                   src/rasterizer.cpp
                  viewport transform -> per-triangle MSAA coverage test
                  -> per-sample depth test + attribute interpolation
                                   |   ResolvePixel(x, y)
                                   v
                            BuildFrameText                src/frame_text.cpp
                  resolve samples -> color + alpha -> ramp character -> escape codes
                                   |   one string per frame
                                   v
                              Terminal                    src/terminal.cpp
                            single fwrite to stdout
```

| Path | Responsibility |
|---|---|
| `src/mat3.hpp`, `mat4.hpp`, `operations.hpp`, `quaternion.*` | Vectors, matrices, transforms, quaternions (header-only math is inlined for speed) |
| `src/object.*`, `triangle.*`, `scene_graph.*` | Meshes and the transform hierarchy |
| `src/camera.*` | View and projection matrices, `lookAt` |
| `src/pipeline.*` | Per-frame transform of the scene into screen-space triangles |
| `src/rasterizer.*` | Software rasterizer: coverage, depth, MSAA, resolve (no terminal dependency) |
| `src/frame_text.*` | Turns resolved pixels into the text frame |
| `src/terminal.*` | Terminal session (ncurses setup and teardown) and output |
| `src/main.cpp` | Main loop, frame pacing, performance panel |
| `tests/` | 65 GoogleTest cases |

The rasterizer and frame builder have no terminal dependency, so they are tested directly: the tests build tiny 8x4 or 16x16 frames, rasterize triangles into them, and check the resulting pixels and output text.

## Testing

`make test` runs 65 tests covering the math library, scene graph, camera projection and `lookAt`, rasterizer coverage (full, partial and zero coverage, depth ordering, interpolation, degenerate and huge triangles), the frame text (row structure, color and character selection, overlay placement) and the transform pipeline (including the vertex buffer limit).

I also run the suite under AddressSanitizer and UBSan:

```sh
make test CXXFLAGS="-std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined" \
          LDFLAGS="-fsanitize=address,undefined"
```

## Things I ran into

- Frames scrolled off-screen. ncurses turns off the terminal's newline-to-CRLF translation, so a bare `\n` after a full-width row wrapped and scrolled the frame. Rows are now positioned with explicit cursor moves, and a test guards it.
- A buffer overflow only the sanitizer showed. The vertex-buffer bounds check ran once per object instead of once per triangle. A mesh with more than about 3,300 triangles wrote past the array. It's now checked per triangle, with a regression test.
- Burst of frames after a stall. The loop kept a fixed schedule, so after a pause it ran frames back to back to catch up. It now drops missed slots, and the animation advances by measured delta time.
- Picking the character ramp. I measured each glyph's ink coverage and how centered the ink is with a small throwaway TrueType parser. A glyph like `P` has plenty of ink but all of it sits in one corner, so it looks emptier than its coverage suggests.

## Limitations and ideas

- No near-plane clipping yet, so geometry that crosses the camera plane can distort. Frustum culling is a stub.
- No back-face culling and no top-left fill rule.
- Vertex colors only: there is no lighting, texturing or perspective-correct interpolation.
- Alpha selects the character but does not blend with what is behind it.
- Fixed vertex buffer (about 3,300 triangles per frame), and only a built-in box mesh.
- No keyboard input or camera control yet. ncurses is already in place for it.
- The terminal size is read once at startup.

## AI Disclosure

I wrote this project with no direct AI assistance besides researching up to commit [`4aeb640`](https://github.com/ba2hankaya/TerminalRasterizerCPU/commit/4aeb640) ("Add tests"). AI was used for a few parts of that code:

- the box mesh data and the dimension check in `Object` (`createBox` and `validateDimensions`), which are marked as AI-generated in the source
- the unit tests, which were AI-generated
- the `Makefile`, which I wrote mostly myself but with some AI help in its initial version

Everything after that commit was done with very controlled use of an AI assistant (Claude Code), with me directing each change and making the decisions, overviewing the results, and making manual edits and fixes. The AI-assisted work was:

- 4x MSAA and per-sample resolve, vertex color interpolation, and the truecolor text output
- the performance panel and the frame pacing and delta-time changes
- the header/implementation split and the `Terminal` / `frame_text` / `pipeline` refactor
- the signature clean-up (pass by reference, `const`, `inline`)
- the tests added in that period (48 of the 65 tests; the other 17 come from the earlier AI-generated suite mentioned above, with a couple of them updated), and the bug fixes found along the way
- the glyph measurement that the character ramp is based on

You can see exactly which commits those are with `git log 4aeb640..HEAD`.

## Credits

- Square font by Wouter van Oortmerssen, <https://strlen.com/square/>, licensed under [Creative Commons Attribution 3.0 Unported](https://creativecommons.org/licenses/by/3.0/). The unmodified file is included in `assets/fonts/` with its license notice in [`assets/fonts/license.txt`](assets/fonts/license.txt). The program doesn't need it to build or run.
