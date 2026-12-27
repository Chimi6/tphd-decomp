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
| 0x02BE427C-0x02BE4D7C | `GXHDMemory`: start of GX2, the picture buffers of both screens, the two fast heaps (`GXHDPageHeap`, 0x02BEAAFC-0x02BEADA0), waiting for the display |
| 0x02BE4D7C-0x02BE727C | `GXHDConvert`: pictures in GX's formats become GX2 textures |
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
- Pictures without a .gtx are converted once from GX's format, with their palette (next section).
- Destinations of `GXCopyTex` are buffers that GX2 can draw into. `GXHD_allocImageKey` gives out addresses from 0xC0000000 on that are only names for such pictures: there is no memory behind them.
- The filter becomes a GX2 sampler when it changes. Textures that move others by whole texels keep a filter of their own.

### What is done to each format
A picture is written as plain rows of pixels, then GX2 copies it into its own order. Nothing is scaled or compressed.

| GX format | GX2 format | Read as | What happens |
|---|---|---|---|
| I4 | R8 | r r r r | a shade 0-15 is multiplied by 17 |
| I8 | R8 | r r r r | only the order of the pixels |
| IA4 | R4 G4 | r r r g | only the order of the pixels: low bits are the shade, high bits alpha |
| IA8 | R8 G8 | r r r g | the two bytes change places: shade first |
| RGB565 | R5 G6 B5 | as it is | red and blue change places, the 16 bits are stored with the low byte first |
| RGB5A3 | R8 G8 B8 A8 | as it is | the bits move to the top of each byte and the low bits stay 0: opaque colours end at 248, colours with alpha at 240, alpha itself at 224 |
| RGBA8 | R8 G8 B8 A8 | as it is | the two halves of a block (alpha and red, green and blue) are put together |
| CMPR | BC1 | as it is | stays compressed: 8 x 8 blocks are split into 4 x 4, the bytes of both colours are swapped, the four pixels of each row are turned round |
| C4, C8, C14X2 | the palette's: IA8 as R8 G8 (r r r g), RGB565 as R5 G6 B5, RGB5A3 as R8 G8 B8 A8 | as the palette | every pixel is replaced by its colour, there are no palettes afterwards |

- Alpha of I4 and I8 is the shade itself, as on the GameCube.
- The missing low bits of RGB5A3 are a loss of the original game: full white comes out slightly darker (248 of 255). A port that fills them would be brighter than the Wii U.
- Smaller versions of a picture are taken over only when the filter uses them (`GX_NEAR_MIP_NEAR` and up): the number is the highest level of detail + 1, at most as many as the longer side has halvings. Each side stops at 1 pixel, for CMPR at 4.
- A picture with a palette is converted with the palette that is loaded at that moment. The texture is found by the address of the picture alone, so another palette later does not change it.
- Z formats and unknown ones are not converted. They, and names without a picture, give a texture of 64 x 64 with grey and blue squares.
- Buffers for `GXCopyTex` are R8 for I4 and I8, R8 G8 for IA4 and IA8, R5 G6 B5 for RGB565 and R8 G8 B8 A8 for RGB5A3, RGBA8 and CMPR.

## Memory
- The console's fast memory (32 MB) and the part that belongs to the program in front (40 MB) are each given out in pages of 4 KB, first gap first. The colour and depth buffers are in the fast memory, the two pictures of each screen that are shown in the other.
- Everything else, also converted textures, comes from the normal heap.
- Two pictures a screen are used in turn, and a new one is shown at every second refresh: 30 a second. At most one finished picture waits.
- When the HOME menu comes to the front, the layer waits for the drawing to end and remembers the time. `GXHD_getTime` is the clock without these pauses.

## Models
Display lists of vertices are not run at each draw. The first time, `GXHD_getShape` turns one into a buffer of triangles with float vertices and keeps it by the address of the list (4096 places). It is made again when the arrays are other ones. Shapes that come finished with a .gtx file (`GMX2`) are registered like the textures.

### Display lists
`GXCallDisplayList` (`src/RVL_Wrap/gx/GXDisplayList.cpp`) looks at the first byte:
- 0x80 or higher: vertices. `GXHD_getShape` finds or makes the shape, `GXHD_drawShape` draws it with one call.
- Otherwise it is a list of settings, such as those of a material. The commands for the GameCube's registers are read one by one and given to the setters of the layer. Fog and indirect matrices are spread over several registers and are set at the end.
- Lists of materials do not hold the address of a picture. `loadTexNo` asks for the texture when the material is made and writes its number; the commands for size, filter and palette are filled up with commands that do nothing, so the lists keep their old length. A picture without data gets the number 0xFFFFFFFF.

What the readers do with the registers (all numbers in the list are big-endian):

| Command | Registers | Becomes |
|---|---|---|
| 0x61 (BP) | 0x00 | numbers of TEV and indirect stages, culling; only the parts that the mask lets through |
| | 0x06-0x0E | a column of an indirect matrix, 11 bits with a sign, 1024 is 1.0; two bits of its scale each |
| | 0x10-0x1F, 0x25-0x27 | indirect stages |
| | 0x28-0x2F | textures and colour channels of two stages each. Channel 7 is "none" here, not "zero" |
| | 0x40-0x42 | depth test; blending and the two write switches (with the mask); fixed alpha, which does nothing |
| | 0x9C-0x9F, 0xBC-0xBF | HD only: the number of the texture for the maps 0-3 and 4-7. Its mode and size come with it |
| | 0xC0-0xDF | even: colour of a stage, odd: its alpha and swap modes. Bias 3 means a comparison |
| | 0xE0-0xE7 | TEV colours, or constant colours if bit 23 is set, as numbers of 11 bits with a sign / 255 |
| | 0xEE-0xF2 | fog, collected |
| | 0xF3, 0xF6-0xFD | alpha test; swap tables and the selection of constants (with the mask) |
| | 0xFE | the mask: which bits of the next command count. Every other command sets it back to all bits |
| 0x08 (CP) | 0x30, 0x40 | current matrices |
| | 0x50, 0x60 | what a vertex holds |
| | 0x70-0x97 | the eight formats |
| | 0xA0-0xBF | addresses and strides of the arrays |
| 0x10 (XF) | 0x0000-0x05FF | matrices of positions, texture coordinates, normals (from 0x400), second matrices (from 0x500) |
| | 0x0600-0x067F | lights, word by word |
| | 0x1009-0x1011 | number of channels, their colours and settings |
| | 0x1020, 0x103F | projection, number of texture coordinates |
| | 0x1040-0x1047, 0x1050-0x1057 | texture coordinates: kind and source; second matrix and normalising |

- All other registers (sizes, filters and palettes of textures, copies, viewport) are read over. The maps' settings on 0x80-0x9B and 0xA0-0xBB therefore have no effect.
- The sources "tangent" and "binormal" of a texture coordinate change places: `J3DGDSetTexCoordGen` writes them as 4 and 3, the reader takes 4 for the binormal.
- Vertices between settings are drawn one by one like the game's own (`GXBegin` to `GXHD_end`). Colours of 16 bits in them are left out: nothing is written for them.

### A shape (`J3DShape`)
A shape has one or more matrix groups, each with up to ten matrices and a display list. There are two ways to draw it, `setArrayAndBindPipeline` chooses:

| Case | Matrices | Draws |
|---|---|---|
| the first mesh (`J3DShapeMesh`, from the .gtx file) says that its vertices choose a matrix | the groups are loaded one after the other, each time all ten matrices are copied into one block of 0x1E0 bytes a group (words byte-swapped), which is given to `GXHD_setMatrixBlock` | one, with the first group's display list as the key |
| all others | loaded before each group | one a group |

- Buffer 0 holds the vertices of the shape. Buffer 1 (`GXHD_setInstanceArray`) has two uses: the parts of each instance (next section), or, for a model that the processor bends, new positions (12 bytes) or positions and normals (24 bytes) for each vertex. In the second case another fetch shader takes these from buffer 1.
- `drawFast` and `simpleDrawCache` leave buffer 1 alone while several models are drawn at once.
- `J3DShapeDraw::addTexMtxIndexInDL` no longer writes a longer display list. It sets two bits for the texture coordinate in the shape: the vertices' matrix number then counts for the coordinate too.
- `drawMesh` draws the meshes only, without display lists and with the material that is set already.

### Many models at once
When a material's shape comes from several models (`J3DMatPacket::draw` with more than one shape packet), its models only differ in colours and fog (`mDiffFlag` 0x11000084) and the shape has no matrix of its own per vertex, all are drawn with one call. Each instance has in this order, in big-endian memory that lives for one frame:

| Flag | Bytes | What |
|---|---|---|
| 0x01 | 0x30 | position matrix (always) |
| 0x02 | 4 | ambient colour, if the first channel is lit and does not take it from the vertices |
| 0x04, 0x08, 0x10, 0x20 | 8 each | TEV registers PREV, 0, 1, 2, four 16-bit numbers; only those that a stage reads |
| 0x40 | 0x14 | fog: colour, then three numbers for the formula and an unused one (always) |

A second lit channel makes this impossible: then the models are drawn one after the other. Everything else (textures, constant colours) comes from the first model.

Models that the processor bends get their positions (and normals) in a new buffer for each frame, `J3DDeformData::makeMeshVtx`.

## Screens
- The television's picture is 1920 x 1080 with depth, the GamePad's 854 x 480 without depth.
- Places and sizes in GX calls are for 640 x 456 and are scaled, unless option 0 is set.
- `GXHD_copyDepth` makes the depth a texture. Three copies are used in turn, so that the processor can read an old one without waiting.
- Two frames of memory (10 MB each) are used in turn for vertices and uniform blocks.

### One frame
The game loop (`main01`) makes one picture each time round:

1. `GXHD_beginFrame` waits until at most one finished picture is still in front of the display, then clears both screens and starts drawing on the television's. This is the only place where the game's speed is tied to the display: 30 a second.
2. The game runs. `mDoGph_Painter` comes first and draws the lists that the pass before filled. Then the actors move and fill the lists again.
3. `GXHD_endFrame` copies the pictures of the television and the GamePad to the buffers that are shown, asks for the swap and changes to the other memory for one frame. It does not wait.
4. `mDoHdProc_update` answers the console (HOME menu, closing the game).

`JFWDisplay` and `JUTVideo` of the GameCube version are still called in between, but little is left of them:

| Call | What it still does |
|---|---|
| `beginRender` (start of the painter) | Takes the time since the last call. Changes to the other one of its two buffers, sets depth test and depth clear value, throws old textures and vertices away. Clearing the picture and waiting for the next refresh are gone |
| `endRender` (end of the painter) | Moves and draws the fader over the picture, then the debug texts, the console window and the bars that show the load. Works out how far the frame is from the next refresh (`mCombinationRatio`) |
| `endFrame` (after the actors have filled the lists) | Only measures time for the bars. Waiting for the graphics chip and the alarm for a hanging one are gone |

- The two buffers of `JUTXfb` (640 x 456, 2 bytes a pixel) are still taken from the second root heap, but no picture ever gets there: `GXCopyDisp`, `GXDrawDone`, `GXFlush`, `VISetNextFrameBuffer` and `VISetBlack` are empty functions. A port can leave them out.
- The refresh counter and the two callbacks of `JUTVideo` run from an alarm that repeats, not from the display.
- `JFWDisplay` can show a line of text for a number of frames; nothing in the game asks for it.

## Files on the disc
`src/RVL_Wrap/dvd/DVDRegister.cpp` (the other DVD calls, 0x02BD2CC8 and 0x02BD31EC-0x02BD4E10, are not written yet).
- The GameCube's DVD calls run on the console's file system, below `/vol/content`. Paths are looked up in a register of 16384 places (large and small letters are the same), filled from lists that come with the game: one with path and size of every file, one with packed size, size and path of the compressed files, one with the files that stay in memory.
- Compressed files are zlib or gzip. They can only be read from their start.
