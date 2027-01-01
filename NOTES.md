# How it works

Nothing of the game is in this repository. What is here is the 3DS that the game
finds around itself.

## The program (`src/program.cpp`, `src/memory.cpp`)

- The 3DS's ARM11 (ARMv6K, VFPv2) and the Vita's Cortex-A9 (ARMv7, NEON) run the
  same user code. `code.bin` is read from the player's own image at each start,
  unpacked and put in memory that may hold instructions
  (`sceKernelAllocMemBlockForVM`).
- The Vita does not give the addresses that the game was linked for (0x100000 on), so
  the program is **moved**: `src/table.inc` lists the 41287 words that hold
  one of its own addresses, and 46 more that hold the 3DS's memory areas. They
  are positions only, found with `tools/mktab.py`. The words themselves come from
  the player's copy.
- `svc`, the reads of the thread's own area (`mrc p15`) and the old barriers are
  replaced by branches to small stubs, or by the ARMv7 instructions.

## The kernel (`src/kernel.cpp`, `src/start.S`)

- The game's threads are stacks of ours, all on one thread of the Vita. Another
  one comes to the front only inside a call, as on the 3DS's single core for
  programs.
- The Vita ends a program whose stack pointer is outside its thread's stack. All
  of these stacks are therefore inside the main thread's own.

## The services (`src/services.cpp`)

The files of the cartridge, saves, buttons, the screens' queue, the settings, the
sound chip's door, the system's keyboard (the Vita's own), and `ir:USER`: the game knows the second
stick, ZL and ZR only as the old console's added stick, whose part a New 3DS plays.

The gyroscope and the accelerometer are the Vita's, turned to the 3DS's axes, at the 3DS's hundred
readings a second. Saves are written by another thread: only the program's thread that asked waits.

## The picture (`src/pica.cpp`, `src/render.cpp`, `src/shader.cpp`, `vita/gxm.cpp`)

- The game writes lists of commands for the PICA200. They are read, and each draw is
  made again with GXM at 960x544.
- The PICA200's vertex program and its six colour stages become Cg text, compiled on the
  console. `shaders.txt` lists the *settings* of the combinations the game uses
  (found by visiting every scene on a PC), so that all are ready before playing.
  Any other is written to `mm3d_new_shaders.txt`.

- On the PICA200 nothing multiplied by infinite is nothing. On other chips it is no number,
  and the draw disappears (the menus' cursor did, at depth 0). `1 / x` therefore stops at a very
  big number.
- A blend by a constant alpha, which GXM does not have, is made by giving that alpha to the
  colour.
- Both screens are drawn in the same memory, one after the other: a view of the whole screen tells
  which it is. The lower one comes first, so a picture is complete only with the upper one.
- Nearly all it draws says "blend: what comes, times one, and nothing of what was". Given to GXM as a blend, the GPU draws
  everything that is hidden too; it is no blend, and only what is seen is drawn then.
- Blended things of the place (sparks, trails) are cut at the near plane by the vertex program (`CLP0`): on the 3DS what is
  closer to the eye than that is not seen, and here it was stretched over the screen.
- Menus: *(0x72F5BC): +8 the one that is open, +0xC the one that comes next; the menus are at 0x656B08.. (book, gear,
  items, map, masks). Writing the next one is all that the buttons on the glass do (from Project Restoration).
- What the game draws or copies outside the screens (the glow: 17 small passes) goes to textures of
  their own (`devTarget`, `devCopy`).
- The PICA200's lights are computed for each vertex, and for each point only with normal maps or its
  tables. There are two kinds of vertex programs with lights (two lights, or four with a reach):
  everything else about them is a number, because each program takes seconds to compile.
- A graphics program that is missing is compiled on another core, and what needs it is not drawn
  meanwhile.
- Large textures are kept by what is in them, because the program has the same font at two places
  and loads it again with each menu. Those with only an alpha take one byte for each point.
- Textures live in 77 MB of video memory. Those not used lately are given up when it is 80 % full.

## All on one screen (`src/hud.cpp`)

The game is not changed and does not know of it. What it draws on the lower
screen is kept until that screen is complete. All of it is rectangles whose places
are among the vertex program's constants, so each one's place is known, and which
ones there are tells which menu it is. While playing, the rectangles of each piece
(hearts, items...) are drawn over the finished upper screen, with another viewport;
the panels behind them are left out. A menu fills the height, and what the upper
screen says of the chosen thing can be put over it. The buttons that open menus touch the lower screen for the player.

## Vertices that stay

Nearly all vertices are where they were in the frame before, and the game tells the
GPU of each place that it writes. So the second time that something is drawn,
what was put together for the Vita is kept, and used until the game writes there or
some frames go by without it. `STILL=1` checks on a PC that this holds.

## The text in high definition (`src/text.cpp`)

The game has its letters in one texture of 256x256, 16x18 for each. When it is
seen, one of 1024x1024 takes its place, with the letters of a free font
(`font/font.bin`, made by `tools/font.py`), each at the place and as wide as the
one it stands for. Titles and buttons are pictures, and stay as they are.

## The sound (`src/dsp.cpp`, `vita/audio.cpp`)

The sound chip's own program is not run. What it does for the game (24 voices,
ADPCM, filters, mixing, delay) is written again and runs on another core.

## The cores

| Core | Work |
| --- | --- |
| 0 | the game |
| 1 | the picture: reading the lists, preparing the draws |
| 2 | sound, files, compiling |

## Looking for errors on a PC

`pc.sh` makes the same program for Linux on ARM (`qemu-arm`), without a picture:

- `ref` has everything where the 3DS has it, and `moved` elsewhere, as on the Vita.
  Both play the same buttons (`-m seed`) and at the end all of their memory must be
  the same, but for the addresses (`CTR_STATE=file`).
- `LEARN=1` reports each use of an address that was not moved.
- `-g first:last` walks through the areas, `-m seed` presses buttons. `-l file` keeps the recipes of the
  graphics programs, and `-d N` keeps frames that `pc/gl.cpp` draws with OpenGL.

## What test 5 on the console showed

- What is drawn elsewhere for use as a texture (the glow) was thought to be old when more than 128 notices of
  written memory had come since: the list forgets the oldest. Then what was in memory was drawn. Now each
  notice marks at once what it touches.
- GXM does not cut at the viewport, and by tiles only at the region. `gHudCut` is for the small map and the place's map.
- From one menu to the next the game shows the place for a moment. The last picture stays meanwhile (`gHudHold`).
- `vita/main.cpp` has a thread that writes down where the program is if its pictures stop.
- A shader that is not in the list is made while playing, and what needs it is not drawn until then. The thread that makes
  them only began after a start with something to prepare: from the second start on, new things were never seen.

## After test 8

- The menus: *(0x72F5BC) + 8 is the open one and + 0xC the next. `src/one.cpp` writes the next one itself instead of touching
  tabs, makes the menus' films twelve times faster (0x179E7C) and keeps the last picture until the new one has settled.
- A flash of light still comes on the console and never on a PC. `vita/moment.cpp` keeps the draws of the last second or so,
  written down when L and R are pressed together; `tools/moment.py` reads them.
- The upper screen is drawn straight into what is shown when it fills it.
- The program says in every picture that all of its memory may have been written, so every texture in use was looked at
  whole: 0.8 MB a picture in A Link Between Worlds, 1.3 MB in a menu of Majora's Mask 3D, about 15 ms of the picture's
  thread, which no measure in the log explained. Now what has been still for a while is only looked at in part (`lookSame`).
- A flash is also looked for in the small pictures (`look` in `vita/moment.cpp`): much lighter than before and
  than after, for one to eight pictures. It goes to the log with what is drawn only then, and the best are saved.

## After test 10

- The flash of light was two things. `tools/mktab.py` had taken a word of an index table (0x627DD4) for an address and moved
  it, so a triangle of one effect went across the picture: four words like it are out of `src/table.inc`. And the
  console sometimes showed a picture half made, when the upper screen took long (`gpuRefresh`).
- The cheats (`src/cheats.cpp`) write where the game keeps the save, by the addresses of MM3D-PC and Project Restoration.
  Time stands still: the hour is put back each frame.
- The engine (`src/pica`, `render`, `shader`, `vs`, `vita/gxm`, `moment`) is the same in Super Mario 3D Land, Majora's
  Mask 3D and A Link Between Worlds. `src/game.h` has what differs.
- Solid things are drawn first, then those with holes, then what is blended; the stencil keeps the order where it matters.
- All graphics programs are in `shaders.bin`, which is read whole at the start.
- ETC1 textures are only taken by GXM with `SCE_GXM_INITIALIZE_FLAG_EXTENDED_FORMAT`. Without it each one failed, its words stayed as they were,
  and the GPU stopped. A format that is refused at the start is now decoded, and a texture that fails is never drawn with.
- `sceGxmInitialize` refuses any flag: the extended formats need `sceGxmVshInitialize`. If that fails, the program begins without them and decodes ETC1.
- While nobody plays (`*(0x72F5BC)+8` is the title 0x6F7FBC or the files 0x6F79DC) the lower screen is never put over the upper one: in the last pictures of the files it was, a flash.
- While a message is open, what is at A's place on the upper screen is the sign that it goes on, and it stays where it is.
