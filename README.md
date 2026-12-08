# ShapeShift (`shapeshift`) for OBS Studio 33

**ShapeShift** is a GPU-accelerated video filter plugin for **OBS Studio 33+** (`33.0.3`) that lets you apply advanced visual masks to your webcam, video sources, or stream elements beyond standard rectangular cropping.

## Features

- **Rounded Rectangle** — Smooth rounded edges with either a unified corner radius or independent Top-Left, Top-Right, Bottom-Right, and Bottom-Left radii.
- **Circle / Ellipse** — Crisp circular facecams (`Lock 1:1 Aspect`) or stretched elliptical cutouts.
- **Diagonal Cut / Ribbon** — Slice any angle across a source for dynamic side-by-side layouts, or switch to **Ribbon / Dual-Edge Strip** for angled banners.
- **Polygon & Star** — 3 to 12 sides (triangle, diamond, hexagon, octagon, etc.) with optional **Star Shape** inner radius and corner rounding.
- **Arch / Camera Portal** — Rounded-top portal frame ideal for facecams.
- **Heart & Squircle** — Smooth superellipse (squircle) and heart silhouettes.
- **Custom Image Mask** — Load any PNG/JPG/WebP/GIF/TGA overlay mask (including starter masks in `data/masks/`) using Alpha, Luminance, or RGB channels with Stretch/Contain/Cover fitting and live file auto-reload.
- **Edge Feathering, Invert & Frame Border** — Anti-aliased smooth edges, mask inversion, adjustable outside opacity, and an optional inner/centered/outer colored border.

## Usage in OBS Studio 33

1. Right-click any source (e.g. **Video Capture Device**) -> **Filters**.
2. Under **Effect Filters**, click **+** and select **ShapeShift**.
3. Pick a **Mask Shape**, adjust position, size, rotation, edge softness, and optional border.

## Packaging & Release Bundles (OBS Studio 33)

This repository is configured with OBS Studio `33.0.3` (`obs-deps` `2026-10-23`), OBS 33 `manifest.json`, and GitHub Actions CI workflows (`.github/workflows/`) that build and bundle all four release archives:

- **`windows-installer.zip`**: Contains `shapeshift-<version>-windows-x64.msi` (WiX v5 `.msi` installer that installs to `%ProgramData%\obs-studio\plugins\shapeshift`).
- **`windows.zip`**: Portable OBS 33 Windows plugin folder (`shapeshift/shapeshift.dll` + `shapeshift/data/`).
- **`macos-universal.zip`**: Universal (Apple Silicon + Intel) macOS `.pkg` installer and `.plugin` bundle (`shapeshift.plugin`).
- **`OBS33-linux.zip`**: Ubuntu/Linux `.deb` package and `.tar.xz` archive using OBS 33's `obs-modules/plugins` layout.

## Building via GitHub Actions

1. Initialize a Git repository in this folder and push to GitHub (`main` or `master` branch, or push a version tag such as `1.0.0` to draft a GitHub Release automatically):
   ```bash
   git init -b main
   git add .
   git commit -m "Initial OBS 33 ShapeShift plugin"
   git remote add origin https://github.com/<your-user>/shapeshift.git
   git push -u origin main
   ```
2. Open the **Actions** tab on GitHub (or run **Dispatch -> build**) and download `windows-installer`, `windows`, `macos-universal`, and `OBS33-linux` from the workflow artifacts (or from the drafted Release when pushing a semver tag like `1.0.0`).
