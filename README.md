# ShapeShift

[![OBS Studio](https://img.shields.io/badge/OBS%20Studio-33.0%2B-302E31?logo=obsstudio&logoColor=white)](https://obsproject.com/)
[![License: GPL v2](https://img.shields.io/badge/License-GPL%20v2-blue.svg)](LICENSE)
[![Build & Release](https://github.com/bkonai00/shapeshift/actions/workflows/push.yaml/badge.svg)](https://github.com/bkonai00/shapeshift/actions/workflows/push.yaml)

**ShapeShift** is a GPU-accelerated video filter plugin for **OBS Studio 33+** that lets you shape, frame, and stylize webcams, video sources, media sources, and scenes—far beyond standard rectangular cropping.

---

## Highlights

- **Smooth Anti-Aliased Edges** — Signed-distance-field (SDF) shader rendering keeps edges crisp at any canvas resolution (720p, 1080p, 4K, vertical).
- **8 Mask Modes** — Rounded Rectangle, Circle/Ellipse, Diagonal Cut/Ribbon, Polygon/Star, Arch, Heart, Squircle, and Custom Image Masks.
- **Built-in Frame Borders** — Add Inner, Centered, or Outer colored borders directly around any shape without needing separate overlay graphics.
- **Cross-Platform** — Native builds for **Windows (x64)**, **macOS (Universal: Apple Silicon + Intel)**, and **Linux (OBS 33)**.

---

## Mask Shapes & Features

| Shape | Key Controls |
| :--- | :--- |
| **Rounded Rectangle** | Unified corner radius or independent **Top-Left / Top-Right / Bottom-Right / Bottom-Left** radii, size, position, rotation |
| **Circle / Ellipse** | **Lock 1:1 Aspect** for perfect circular facecams, or stretch freely into ovals |
| **Diagonal Cut / Ribbon** | Arbitrary cut angle (`-180°` to `+180°`), position offset, and **Ribbon / Dual-Edge Strip** mode |
| **Polygon / Star** | `3–12` sides (triangle, diamond, hexagon, octagon, etc.), **Star Shape** inner radius ratio, corner roundness |
| **Arch / Camera Portal** | Rounded-top portal silhouette with adjustable bottom corner rounding |
| **Heart** | Analytic smooth heart silhouette with aspect and rotation controls |
| **Squircle** | Superellipse frame with adjustable curvature (`1.5`–`8.0`) |
| **Custom Image Mask** | Load any `PNG`, `JPG`, `WebP`, `GIF`, or `TGA` mask (`Alpha`, `Luminance`, `R`, `G`, `B`), **Stretch / Fit / Cover** scaling, threshold, and live auto-reload when edited on disk |

### Global Styling Controls
- **Edge Feather / Softness (px)** — Smoothly blend your camera or source into your layout.
- **Invert Mask** — Flip inside/outside to punch shaped cutouts out of overlays or backgrounds.
- **Outside Opacity (%)** — Keep the masked-out region subtly visible instead of fully transparent.
- **Add Frame Border** — Inner, Centered, or Outer outline with adjustable width and RGBA color.

### Starter Mask Templates
Three ready-to-use PNG templates are bundled in [`data/masks/`](data/masks):
- `camera_notched_frame.png` — Chamfered futuristic camera frame
- `diagonal_split_corner.png` — Clean diagonal corner split
- `badge_shield.png` — Crest/shield facecam silhouette

---

## Installation (OBS Studio 33+)

Download the latest release from [**Releases**](https://github.com/bkonai00/shapeshift/releases):

### Windows (`windows-installer.zip` or `windows.zip`)
- **MSI Installer (Recommended):** Extract `windows-installer.zip` and run `shapeshift-<version>-windows-x64.msi`. Installs to `C:\ProgramData\obs-studio\plugins\shapeshift\`.
- **Portable / Manual:** Extract `windows.zip` and copy the `shapeshift` folder into `C:\ProgramData\obs-studio\plugins\` (or `<OBS Portable>\obs-studio\plugins\`).

### macOS (`macos-universal.zip`)
- Extract `macos-universal.zip` and run `shapeshift-<version>-macos-universal.pkg` (supports both **Apple Silicon** and **Intel** Macs).
- Manual install: place `shapeshift.plugin` in `~/Library/Application Support/obs-studio/plugins/`.

### Linux (`OBS33-linux.zip`)
- **Debian / Ubuntu:** Extract `OBS33-linux.zip` and install the `.deb` package:
  ```bash
  sudo apt install ./shapeshift-*-x86_64*.deb
  ```
- **Tarball:** Extract the `.tar.xz` archive into `/usr/` (uses OBS 33's `obs-modules/plugins` layout).

> **Note:** Restart OBS Studio after installing.

---

## Quick Start in OBS

1. Right-click your webcam (**Video Capture Device**) or any video source in **Sources** and choose **Filters**.
2. Under **Effect Filters**, click **+** and select **ShapeShift**.
3. Pick a **Mask Shape** (for example, **Circle / Ellipse** with **Lock 1:1 Aspect**, or **Diagonal Cut / Ribbon**) and adjust the sliders in real time.

---

## Building from Source

ShapeShift follows the official OBS 33 CMake preset structure ([`buildspec.json`](buildspec.json) targets OBS `33.0.3` and `obs-deps` `2026-10-23`).

- **Windows (x64):**
  ```powershell
  cmake --preset windows-x64
  cmake --build --preset windows-x64 --config RelWithDebInfo
  ```
- **macOS (Universal):**
  ```zsh
  cmake --preset macos
  cmake --build --preset macos --config RelWithDebInfo
  ```
- **Ubuntu / Linux:**
  ```bash
  cmake --preset ubuntu-x86_64
  cmake --build --preset ubuntu-x86_64 --config RelWithDebInfo
  ```

Automated cross-platform builds and release archives are configured under [`.github/workflows/`](.github/workflows).

---

## License

ShapeShift is licensed under the **GNU General Public License v2.0** — see [LICENSE](LICENSE) for full details.
