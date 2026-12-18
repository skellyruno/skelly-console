# Changelog — Skelly Console

## v1.0.0 (Release)
- **Pre-DAW VST3 Input Engine**: Up to 8 active channels (starts clean with 1 Mic + 1 Line, active-channel-only DSP), up to 8 VST3 print inserts + headphone-only monitor FX per channel, global `DRY REC`, `0 ms ONLY` plugin filter, and `>1.5 ms` latency warning.
- **64-bit Virtual ASIO Driver (`SkellyASIO64.dll`)**: Zero-copy double-buffered shared memory IPC (`Local\SkellyConsole_SharedAudio_v1`), MMCSS `"Pro Audio"` thread priority, XRUN counter, and live `kAsioResetRequest` buffer-size sync for FL Studio 2026 and all Windows ASIO DAWs.
- **Studio Hardware UI**: Brushed dark-metal chassis with cached resize rendering, JUCE 8 Direct2D GPU acceleration, clean dark-metal knobs, matte-obsidian sculpted faders & horizontal sliders, 3 ms instant linear Mute / Quiet (-20 dB) / Level ramp, and optional headless Blender Cycles `bpy` filmstrip renderer (`scripts/render_assets.bat`).
- **Release Packaging**: Multi-resolution Windows `.ico` & `.rc` version metadata, upgrade-safe Inno Setup installer (`SkellyConsole_Setup_x64_v1.0.0.exe`) with `.skellyconsole` file association, auto-session save/restore, crash logging, and automated GitHub Releases with SHA-256 checksums.
