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
| 0x02BDDD04-0x02BDEE0C | start, the two screens, memory for one frame, copies of the picture |
| 0x02BDEE0C-0x02BE0544 | models: display lists of shapes are turned into vertex buffers once |
| 0x02BE0544-0x02BE33CC | shaders: loaded from files (`Shaders/...`), chosen by the state |
| 0x02BE33CC-0x02BE8400 | `GXHD_flushState`, instancing, textures (.gtx and converted ones) |
| 0x02BE8404 on | not looked at in detail; from 0x02BEA000 on the `SSystem` classes |

## How a draw works
1. The setters (`src/RVL_Wrap/gx`) keep the state in plain variables. What changes the shader (stages, swap tables, texture generators, channels, alpha test, fog type) also sets `GXHD_shaderDirty`; projection and channel colours set `GXHD_xfDirty`.
2. Culling, blending, depth test, colour mask and a single alpha test go to GX2 at once. Two alpha tests in one are done by the shader.
3. `GXBegin` takes memory that lives for one frame. Vertices are written there as big-endian floats (colours stay 4 bytes), interleaved; the format's scale is applied while writing.
4. `GXHD_end` calls `GXHD_flushState`, then `GX2SetAttribBuffer` and `GX2DrawEx`. Quads stay quads.
5. `GXHD_flushState` looks for the shader if it is out of date, binds the textures of the stages, and fills byte-swapped uniform blocks: 1 with projection and colours, 2 with the matrices. Swapped left and right (`GXHD_isMirror`) is done in the projection and in the front face.
