# Changelog — Skelly Console

## 1.7.0 · Premium faceplate

A quieter hardware finish for the existing Console. New type hierarchy, calmer meters, simpler module dividers and a quieter expansion bay leave room for the real controls. Nothing from the 1.6 workflow was removed. See the [40-change visual audit](UI_AUDIT_1_7.md).

## 1.6.0 · Console workflow and finishing pass

More legible signal flow, compact FX access, precise rack navigation, and separate L/R peak readouts. Silent startup, default channel pair and session format are preserved. See [the 40-change audit](UI_AUDIT_1_6.md).

## 1.5.0 · Dark hardware polish

A deeper console finish and clearer separation between the printed path, the cue mix, and monitor output. The input engine, plug-in chains, session format, silent startup, and default Mic/Line pair are unchanged. See [the visual audit](UI_AUDIT_1_5.md) for the 20 before/after fixes and 20 separate refinements. Windows renders cover minimum, default, wide, 125% scale, restored control state, and explicit simulation (no hardware).

## v1.0.0 (Release)
- **Pre-DAW VST3 Input Engine**: Up to 8 active channels (starts clean with 1 Mic + 1 Line, active-channel-only DSP), up to 8 VST3 print inserts + headphone-only monitor FX per channel, global `DRY REC`, `0 ms ONLY` plugin filter, and `>1.5 ms` latency warning.
- **64-bit Virtual ASIO Driver (`SkellyASIO64.dll`)**: Zero-copy double-buffered shared memory IPC (`Local\SkellyConsole_SharedAudio_v1`), MMCSS `"Pro Audio"` thread priority, XRUN counter, and live `kAsioResetRequest` buffer-size sync for FL Studio 2026 and all Windows ASIO DAWs.
- **Studio Hardware UI**: Brushed dark-metal chassis with cached resize rendering, JUCE 8 Direct2D GPU acceleration, clean dark-metal knobs, matte-obsidian sculpted faders & horizontal sliders, 3 ms instant linear Mute / Quiet (-20 dB) / Level ramp, and optional headless Blender Cycles `bpy` filmstrip renderer (`scripts/render_assets.bat`).
- **Release Packaging**: Multi-resolution Windows `.ico` & `.rc` version metadata, upgrade-safe Inno Setup installer (`SkellyConsole_Setup_x64_v1.0.0.exe`) with `.skellyconsole` file association, auto-session save/restore, crash logging, and automated GitHub Releases with SHA-256 checksums.
