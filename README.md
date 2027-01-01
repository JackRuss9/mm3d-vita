# Majora's Mask 3D for the PS Vita

A way to play **your own copy** of *The Legend of Zelda: Majora's Mask 3D*
(Nintendo 3DS) on a PS Vita. It is not an emulator: the 3DS and the Vita have
processors of the same family, so the game's own ARM code runs directly on the
Vita's CPU. This project is everything the game expects to find around it: the
3DS's kernel and services, its graphics chip and its sound chip, written again
for the Vita. It shares its base with
[Ocarina of Time 3D for the Vita](https://github.com/JackRuss9/oot3d).

**No game data is included**, here or in the VPK. The game is read from a file
that you dump yourself from your own cartridge.

> **Status: work in progress, no release yet.** It starts and plays on a real
> Vita: picture at 960x544, sound, saving, and about 30 fps (the speed of the
> original) in the first areas. Only the beginning of the game has been played
> on it.

## What you need

- A PS Vita with HENkaku/h-encore and `libshacccg.suprx` installed, as many
  homebrew games ask for (the graphics programs are compiled on the console).
- Your own dump of the **American version, revision 1 (1.1)**, decrypted, as a
  `.3ds` or `.cci` file. It has English, French and Spanish. Other versions do
  not work: the program checks it and stops.

## Installing

1. Install the VPK.
2. Copy your game to `ux0:data/mm3d/` (any name, ending in `.3ds` or `.cci`).
3. Start it. The **first start takes several minutes** (it can be more than ten),
   because the graphics programs are compiled then, with a bar on the screen. It
   happens only once. START skips the wait, and the rest is compiled while you
   play: things whose program is not ready yet are not drawn until it is.

## Controls

| Vita | Game |
| --- | --- |
| Left stick | Circle Pad |
| Circle, Cross, Triangle, Square | A, B, X, Y (by their place on the 3DS) |
| L, R | L, R |
| START, SELECT, D-pad | the same |
| Right stick | C-stick (camera) |
| Rear touch, left and right half | ZL and ZR |
| Front touch, on the lower screen's picture | the lower screen |
| **SELECT + right stick** left or right | lower screen small, large, hidden, or all on one screen |
| Moving the console | aims in first person, as on the 3DS |
| **D-pad right + Square** | Settings |
| **D-pad left + Circle** | Cheats |

The name of a new game is written with the Vita's own keyboard.

## Settings

Opened with **D-pad right + Square**, and kept in `ux0:data/mm3d/settings.txt`.

| Setting | Values | Default |
| --- | --- | --- |
| Capture with L and R | off, the picture, the picture and the last second | off |
| Draw solid things first (faster) | off, on | on |
| Gyroscope | off, on | on |
| HD text | off, on | on |
| Keep vertices (faster) | off, on | on |
| Language (next start) | Auto (the console's), English, Spanish, French | Auto |
| Lower screen | small, large, hidden, all on one screen | all on one screen |
| Native textures (faster) | off, on | on |
| Screen | 5:3, 16:9 | 16:9 |
| Show FPS | off, on | off |
| Small map (one screen) | off, on | on |
| ZL and ZR | off, front touch, rear touch, front and rear | rear touch |

## Cheats

Opened with **D-pad left + Circle**, all off at first, kept with the settings.

| Cheat | What it does |
| --- | --- |
| Endless arrows and bombs | arrows, bombs, bombchus, sticks, nuts |
| Endless hearts |  |
| Endless magic |  |
| Fly up | L and Circle together |
| Razor sword stays sharp |  |
| Rupees, always full | as many as the wallet holds |
| Time stands still | the clock of the three days stops |

### All on one screen

Placed about as in the SingleScreen mod for Ocarina of Time 3D, but it is this
project's own code and nothing else is needed. Hearts, magic, rupees, keys, the
four items and the small map are on the main picture, and the menus fill it. With
Tingle's map in the corner, A and B are between it and the items.
The front touch works on the items, the menus, and the small map.

| While playing | Opens |
| --- | --- |
| START | the items |
| SELECT | the map |
| SELECT, kept down | the Bombers' Notebook |
| D-pad up | looking around, or the Pictograph Box |
| D-pad down | the ocarina |
| D-pad left, right | what they are in the game (Tatl) |

| In a menu | |
| --- | --- |
| L, R | the menu before or after: gear, map, masks, items |
| START | closes it |
| SELECT | shows or hides what the chosen thing is; in the map, the place's own map large or beside that of Termina |

### Captures

L and R pressed together keep the picture in `ux0:data/mm3d/captures/`, and with it
the last second of drawing in a `.bin`, for looking for errors. With that setting, a
flash of light in the picture is saved by itself too, six times at most. That file has data of
the game: do not publish it.

Saved games are in `ux0:data/mm3d/saves/`.

## Known gaps

- The hint movies of the Sheikah Stone are not shown.
- One way into the Laundry Pool, part of a character's story, ends the program in the tests on a PC.
- There is no 3D effect or StreetPass.

If something fails, the files that help are `mm3d_log.txt`, `mm3d_out.txt` and
`mm3d_new_shaders.txt`, all in `ux0:data/mm3d/`.

## How it works

See [NOTES.md](NOTES.md).

## Building

With [VitaSDK](https://vitasdk.org/) (and its `vitaShaRK` package):

```sh
cmake -S . -B build && make -C build     # build/ctr.vpk
```

`pc.sh` makes a PC program (run with `qemu-arm`) used to look for errors.
`tools/mktab.py` made the table in `src/`. It needs your own `code.bin`
(`CODE=path`). The table holds positions only, not data.

## Credits

- Nintendo and Grezzo: the game.
- [Figtree](https://github.com/erikdkennedy/figtree) by Erik Kennedy (SIL Open Font License): the letters of the HD text.
- [Azahar](https://github.com/azahar-emu/azahar) and Citra, and
  [3dbrew](https://www.3dbrew.org/): what is known about how the 3DS works. The
  code here was written for this project and checked against them.
- [MM3D-PC](https://github.com/Volpe34/MM3D-PC),
  [TriAevum](https://github.com/coccofresco/TriAevum) and
  [Project Restoration](https://github.com/leoetlino/project-restoration): where the game keeps some of its state.
- [vitaShaRK](https://github.com/Rinnegatamante/vitaShaRK) by Rinnegatamante,
  and [VitaSDK](https://vitasdk.org/).
- Made by [JackRuss9](https://github.com/JackRuss9) with Claude (Anthropic).

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). This is a fan project, not
affiliated with or endorsed by Nintendo.
