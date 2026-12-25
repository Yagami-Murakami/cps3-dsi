<p align="center"><img src="assets/banner.png" alt="CPS-3 Engine for Nintendo DSi" width="100%"></p>

<h3 align="center">Arcade CPS-3 code running on a real Nintendo DSi 🔥</h3>

<p align="center">
<a href="#-performance"><img src="https://img.shields.io/badge/DSi_XL-57--59.8_FPS-2ea043?style=for-the-badge" alt="DSi_XL: 57-59.8 FPS"></a>
<a href="#%EF%B8%8F-how-it-works"><img src="https://img.shields.io/badge/CPU-SH--2_to_ARMv5-f88810?style=for-the-badge" alt="CPU: SH-2 to ARMv5"></a>
<a href="#-touch-move-panel"><img src="https://img.shields.io/badge/Fighters-19-c84008?style=for-the-badge" alt="Fighters: 19"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0-1f6feb?style=for-the-badge" alt="License: GPL-3.0"></a>
</p>

<div align="center">

**🇺🇸 English** · [🇧🇷 Português](README.pt-BR.md)

</div>

<p align="center"><img src="assets/gameplay.gif" alt="Chun-Li fighting Yang with the touch move panel on the lower screen" width="560"></p>
<p align="center"><em>🎮 The real program running, frame by frame, captured in the melonDS emulator. Every move is triggered by touching the panel.</em></p>

---

## ✨ Highlights

- 🧠 **Recompiled CPU:** the SH-2 program is translated ahead of time to native ARM code.
- 🎨 **Hardware graphics:** sprites, stages and text drawn by the DSi video hardware.
- 🔊 **16-voice sound** on the console's own sound channels.
- 👆 **Touch move panel:** specials, EX moves and Super Arts for 19 fighters.
- 🚫 **No tricks:** no pre-rendered video, no frameskip, no slowed-down game clock.

> [!IMPORTANT]
> 💿 **Bring your own game.** There is no ROM, BIOS or game file in this repository. The images show the game running from the author's own copy; its characters and artwork belong to Capcom. Unofficial project, not affiliated with Capcom or Nintendo.

## 👊 Touch move panel

<p align="center"><img src="assets/panels.png" alt="Move panels for Chun-Li, Akuma and Alex" width="100%"></p>

Touch a move and the game receives its real inputs, one step per frame.

- 🔴 Red buttons are punches, 🔵 blue buttons are kicks.
- ↔️ Arrows flip with the side your fighter is on.
- 💪 Pick light, medium, heavy or **EX**.
- ⚡ Your Super Art lights up when the gauge is ready.
- ⏸️ Pause from the lower screen, or touch the portrait to see performance numbers.

The panel text is in Portuguese.

## 🚀 Performance

| Version | Where | Fights |
|---|---|---|
| V0.6.4 | 🎮 real DSi XL | 43–52 FPS |
| V0.6.5 | 🎮 real DSi XL | **57–59.8 FPS**, median 9–10 ms per frame |
| V0.7 (this code) | 🎮 real DSi XL | played by the author with no problems reported; FPS not logged yet |

The arcade runs at 59.59 Hz.

🧪 **Checked in V0.7:** 1,000,825 recompiled blocks matched a reference SH-2 (Unicorn), and RAM matched the PC build in every comparison made on melonDS.

## 🕹️ Games

| Game | Status |
|---|---|
| Street Fighter III: 3rd Strike | ✅ Playable |
| Other CPS-3 games | 🔬 Not tested. Each one needs its own keys, idle-loop addresses, profiles and move panel |

## 🐞 Known issues

- During the flash that starts a Super, a black strip can appear at the bottom for a fraction of a second. It is visible in the GIF above.
- Loading screens and some transitions still drop frames.
- Arcade settings are not saved when you turn the console off.
- The 384×224 picture is scaled to 256×192.

## 🛠️ Build

Developed on Windows with Git Bash. You need:

- 📦 [BlocksDS](https://blocksds.skylyrac.net/), installed through MSYS2 in `C:\msys64\opt\wonderful`
- 🐍 Python 3 with `pip install numpy pillow ziglang` (add `unicorn` for the block-by-block check)

```bash
bash tools/preparar.sh your-game.chd your-bios.u2
```

1. 📁 Copy the **contents** of `data_local/sd` to the root of the SD card.
2. ▶️ Open `cps3-dsi.nds` in DSi mode, with SD access.
3. 🪙 Press SELECT twice for coins, then START.

> [!WARNING]
> Never share `data_local/`: it holds files derived from your game. `code.bin` only works with the `.nds` built together with it.

## 🎮 Controls

| Button | Action |
|---|---|
| ✚ D-pad | Move |
| Y / X / L | 👊 Light / medium / heavy punch |
| B / A / R | 🦵 Light / medium / heavy kick |
| SELECT | 🪙 Coin |
| START | ▶️ Start |
| Hold SELECT while opening | 🧪 Test mode |

## ⚙️ How it works

```mermaid
flowchart LR
    A["💿 Your CD and BIOS"] --> B["🔧 PC tools"]
    B --> C["⚡ ARM code"]
    B --> D["🖼️ Graphics and sound"]
    C --> E["🎮 DSi"]
    D --> E
    E --> F["📺 Game on top"]
    E --> G["👆 Panel below"]
```

- **CPU:** `tools/recomp.py` translates the most used blocks. The rest runs in an interpreter. Hot code lives in the DSi's fast memories (ITCM and NWRAM).
- **Video:** graphics become textured quads, with VRAM as a tile cache. New tiles are staged in NWRAM and sent by DMA during VBlank.
- **Idle loops:** a waiting loop is skipped only after a pass is proven to leave the machine state unchanged.

<details>
<summary>🧪 <strong>Test commands</strong></summary>

| Command | Purpose |
|---|---|
| `bash tools/partida.sh 3600 110 data_local/rot/q11.txt` | Scripted match on melonDS, RAM compared with the PC. Set `MELONDS` to a melonDS folder configured for DSi mode |
| `bash tools/golpes.sh` | Runs every panel move inside the game, on the PC |
| `bash tools/som.sh 600 1` | Compares the sound with a model of the original chip |

Some scripts expect folders created during development; read their first lines.

</details>

📖 Full engineering log, in Portuguese: [docs/ANALISE-VIABILIDADE.md](docs/ANALISE-VIABILIDADE.md)

## 📜 License

[GPL-3.0](LICENSE) for the code. The two DSi Makefiles come from [BlocksDS](https://blocksds.skylyrac.net/) (CC0-1.0).

<p align="center">⭐ <strong>Like it? Leave a star!</strong> ⭐</p>
