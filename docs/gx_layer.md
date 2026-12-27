# From GX to GX2

The game still draws with GX. A layer of its own (`RVL_Wrap` in the original's paths) runs that on GX2. Names starting with `GXHD_` are ours.

| Code | What it is |
|---|---|
| 0x02B10000-0x02B2A000 | end of the engine classes, particles (`JPA*`), demos (`JStudio`) |
| 0x02B2A32C-0x02B51CC0 | 2D library (`J2D*`); its material blocks and factory are at 0x02BBA2E8-0x02BC7150 |
| 0x02B51CC0-0x02B88C00 | 3D library (`J3D*`); its material factories are at 0x02BC78AC-0x02BD10C0 |
| 0x02B88C00-0x02BBA2E8 | `JKR*`, `JUT*`, `JAS*`, function values |
| 0x02BD29AC-0x02BD4E10 | files: the DVD calls on top of the Wii U's file system |
| 0x02BD5A00-0x02BDDC84 | GX itself, one group after the other: pixels, copies, vertex formats and draws, lights, fog, stages, textures, matrices, indexed vertices |
| 0x02BDDD04-0x02BE0544 | `GXHDCopy`, `GXHDScreen` (start, frame, the two screens, memory for one frame), `GXHDShape`, `GXHDTimer`, `GXHDCapture` (pictures for the HOME menu) |
| 0x02BE02C4-0x02BE2098 | `GXHDShader`: loads the shaders and finds them |
| 0x02BE2098-0x02BE427C | `GXHDState`: picks the shader, fills the uniform blocks, binds the textures |
| 0x02BE427C-0x02BE4B88 | memory, the picture buffers of both screens (not written yet: only calls of the console's libraries) |
| 0x02BE4B88-0x02BE727C | pictures in GX's formats become GX2 textures (not written yet) |
| 0x02BE727C-0x02BE8404 | `GXHDTexture` (which texture stands for which picture), `GXHDPack` (.pack and .gtx files) |
| 0x02BE8404 on | not looked at in detail; from 0x02BEA000 on the `SSystem` classes |

## How a draw works
1. The setters (`src/RVL_Wrap/gx`) keep the state in plain variables. What changes the shader (stages, swap tables, texture generators, channels, alpha test, fog type) also sets `GXHD_shaderDirty`; projection and channel colours set `GXHD_xfDirty`.
2. Culling, blending, depth test, colour mask and a single alpha test go to GX2 at once. Two alpha tests in one are done by the shader.
3. `GXBegin` takes memory that lives for one frame. Vertices are written there as big-endian floats (colours stay 4 bytes), interleaved; the format's scale is applied while writing.
4. `GXHD_end` calls `GXHD_flushState`, then `GX2SetAttribBuffer` and `GX2DrawEx`. Quads stay quads.
5. `GXHD_flushState` looks for the shader if it is out of date, fills the uniform blocks and binds the textures. Without a shader nothing is drawn.

`include/RVL_Wrap/GXHDSystem.h` lists the functions of the console that the layer needs. A port replaces those.

## Which shader
All shaders were compiled before. `Shaders.pack` holds them and a list of their keys. The key (`GXHD_ShaderKey`) says:

| Part | What it holds |
|---|---|
| vertex | normal yes or no, number of colours and of texture coordinates, instancing yes or no |
| counts | textures, indirect stages, TEV stages |
| matrices | 0: one matrix for the draw, else how many the vertices choose from (10 or 20) |
| channels | which are lit, which take their colour from the vertex; for each lit one its lights and its control bits |
| alpha test, fog | the two comparisons and how they are joined (only if GX2 cannot do it itself), fog type |
| each TEV stage | inputs, operation, output register, bias, scale, clamp; its texture, its colour channel, both swap tables. The last stage always writes the result register |
| each indirect stage | the texture that moves the other one, wrap, format, bias |
| each texture | source of the coordinate, its matrix and second matrix, kind of generator |
| instance | what each instance has of its own: matrix, ambient colour, TEV registers, fog |

- Textures, matrices and lights are numbered in the order in which the stages use them, so the same shader serves many states. Textures that move others come first. The same picture with another coordinate counts as another texture.
- Values (colours, constants, matrices) are not in the key.
- A 32-bit FNV-1a checksum over the parts in use gives the file name, `Shaders/rvl_wrap/gx_<checksum>.gsh`, and the place in a table of 2048.
- The vertex shader has names for its inputs: `aAnimIndex`, `aPosition`, `aNormal`, `aColour[n]`, `aTexCoord[n]`, `aInstance...`.
- Eleven more shaders are for the layer and the game's picture effects: depth of field, bloom, blur, copies, text.

## Uniform blocks
All words are byte-swapped, all matrices are rows of four floats. The blocks lie in the memory for one frame.

| Block | Bytes | What it holds |
|---|---|---|
| vertex 1 | 0xA0 | projection (4 x 4), 2 ambient and 2 material colours, 4 numbers and the colour of the fog. Only written when something of it changed |
| vertex 2 | 0x30 or 10 or 20 x 0x30 | the position matrix, or all matrices. A finished block can be given with `GXHD_setMatrixBlock` |
| vertex 3 | n x 0x30 | matrices of the texture coordinates, in the order of the key |
| vertex 4 | n x 0x50 | lights: colour, position, direction, angle attenuation, distance attenuation (16 bytes each) |
| pixel 1 | 0x40 + 0x10 a TEV stage + 0x20 an indirect stage + 0x10 | the 4 TEV registers, the constant colour each stage selected, the indirect matrices with 1 / width and 1 / height as fourth numbers, the references of the alpha test |

## Textures
- A `GXTexObj` keeps address, size, format and filter. The layer finds the texture by the address (32-byte steps) in a table of 4096.
- .gtx files come with the game's archives. When one is loaded, its textures are registered for the addresses of the pictures that they replace. Their size can be larger than the one in the `GXTexObj`.
- Pictures without a .gtx are converted once from GX's format, with their palette. This code is only looked at from outside so far.
- Destinations of `GXCopyTex` are buffers that GX2 can draw into. `GXHD_allocImageKey` gives out addresses from 0xC0000000 on that are only names for such pictures: there is no memory behind them.
- The filter becomes a GX2 sampler when it changes. Textures that move others by whole texels keep a filter of their own.

## Models
Display lists are not run at each draw. The first time, `GXHD_getShape` turns one into a buffer of triangles with float vertices and keeps it by the address of the list (4096 places). It is made again when the arrays are other ones. Shapes that come finished with a .gtx file (`GMX2`) are registered like the textures.

## Screens
- The television's picture is 1920 x 1080 with depth, the GamePad's 854 x 480 without depth.
- Places and sizes in GX calls are for 640 x 456 and are scaled, unless option 0 is set.
- `GXHD_copyDepth` makes the depth a texture. Three copies are used in turn, so that the processor can read an old one without waiting.
- Two frames of memory (10 MB each) are used in turn for vertices and uniform blocks.
