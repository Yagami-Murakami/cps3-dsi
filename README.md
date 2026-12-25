# CPS-3 engine for Nintendo DSi / DSi XL

**English** · [Português (Brasil)](README.pt-BR.md)

Runs CPS-3 arcade code on a real Nintendo DSi. The SH-2 program is recompiled ahead of time to ARMv5, and sprites, tilemaps, text and sound are mapped to the DSi hardware. No pre-rendered video, no frameskip, no slowed-down game clock.

**Status:** Street Fighter III: 3rd Strike is the only game tested. The other CPS-3 games need their own keys, idle-loop addresses, profiles and move panel.

> **No game data here.** You need your own CD image and BIOS. This is an unofficial project, not affiliated with or endorsed by Capcom or Nintendo.

## Measured results

| Version | Where | Fights |
|---|---|---|
| V0.6.4 | real DSi XL | 43–52 FPS |
| V0.6.5 | real DSi XL | 57–59.8 FPS, median 9–10 ms per frame |
| V0.7 (this code) | real DSi XL | played by the owner with no problems reported; FPS not logged yet |

The arcade runs at 59.59 Hz. Loading screens and some transitions still drop frames.

Checks for V0.7: 1,000,825 recompiled blocks compared with a reference SH-2 (Unicorn), and emulated RAM identical to the PC build in every comparison made on melonDS.

## How it works

- **CPU:** `tools/recomp.py` translates the profiled SH-2 blocks to ARM. The rest runs in an interpreter (`src/sh2_step.h`). Hot code lives in ITCM and in the DSi's NWRAM.
- **Video:** sprites and tilemaps become textured quads, with VRAM used as a tile cache. New tiles are staged in NWRAM and sent by DMA during VBlank.
- **Sound:** the 16 voices play on the DS sound channels, driven by the ARM7.
- **Touch panel:** move list for the 19 selectable fighters, as arcade buttons. Touching a move sends its inputs to the game.
- **Idle loops:** a waiting loop is skipped only after a pass is proven to leave the machine state unchanged.

## Build

Developed on Windows with Git Bash. You need:

- [BlocksDS](https://blocksds.skylyrac.net/) installed through MSYS2 in `C:\msys64\opt\wonderful` (paths are in `dsi/build.sh` and `dsi/make_code.sh`)
- Python 3 with `pip install numpy pillow ziglang`; add `unicorn` for the block-by-block check

```bash
bash tools/preparar.sh your-game.chd your-bios.u2
```

Copy the **contents** of `data_local/sd` to the root of the SD card and open `cps3-dsi.nds` in DSi mode with SD access. `code.bin` only works with the `.nds` built together with it.

**Never share `data_local/`**: it holds files derived from your game.

## Controls

D-pad · Y/X/L punches · B/A/R kicks · SELECT coin · START · hold SELECT while opening for the test mode. Touch the portrait to see performance numbers.

## Tests

| Command | Purpose |
|---|---|
| `bash tools/partida.sh 3600 110 data_local/rot/q11.txt` | Scripted match on melonDS, RAM compared with the PC. Set `MELONDS` to a melonDS folder configured for DSi mode |
| `bash tools/golpes.sh` | Runs every panel move inside the game, on the PC |
| `bash tools/som.sh 600 1` | Compares the sound with a model of the original chip |

Some test scripts expect folders created during development; read their first lines. The full engineering log is in [docs/ANALISE-VIABILIDADE.md](docs/ANALISE-VIABILIDADE.md) (Portuguese).

## License

[GPL-3.0](LICENSE). The two DSi Makefiles come from BlocksDS (CC0-1.0).
