# Skelly Console

**Pre-DAW VST3 Input Console & Virtual ASIO Bridge for Windows 10/11 (64-bit)**

Skelly Console sits between any existing ASIO audio interface and your DAW (FL Studio, Ableton Live, Reaper, etc.), letting you load up to **8 VST3 plugins per input channel** before the signal reaches your DAW, while keeping **per-channel Monitor FX** and **Global Monitor FX** (room/headphone correction) completely unrecorded.

- **Free, no account, no license** — local `.skellyconsole` XML sessions and VST3 cache.
- **Up to 8 Print VST3 inserts per input** (8 input strips) with live per-channel latency readout (`NO DELAY` / `+X.X MS`).
- **Heard, never recorded monitoring** — per-channel Monitor FX + Global Monitor FX (`BYPASS`, `MONO`, `DIM`, `MUTE`).
- **Simulated 8-in / 8-out interface** built in for immediate testing without hardware attached.
- **64-bit Virtual ASIO Driver (`SkellyASIO64.dll`)** with lock-free Windows shared-memory IPC synced to your hardware callback.
- **Auto-updater** via GitHub Releases JSON check.

## Architecture

```
Hardware ASIO Interface
   │  (Input 1..8)
   ▼
SkellyConsole.exe  ──► Input Gain ──► Up to 8 Print VST3s ──► Shared Memory IPC ──► SkellyASIO64.dll ──► FL Studio / DAW
   │                                           │                                           ▲
   │                                           ▼ (Post-Print Tap)                          │ (DAW Master Return)
   │                                  Per-Channel Monitor FX                               │
   │                                           │                                           │
   │                                     Channel Fader ──► Monitor Bus ◄───────────────────┘
   │                                                            │
   │                                                   Global Monitor FX
   │                                                            │
   └──────────────────────── Hardware Output ◄── Level / MONO / DIM / MUTE
```

## Building on Windows 10 / 11 (x64)

### Prerequisites
- Visual Studio 2022 (Desktop development with C++)
- CMake 3.22+
- *(Optional for hardware ASIO)* Steinberg ASIO SDK — download free from Steinberg Developer Portal and extract (e.g. `C:\SDKs\asiosdk`).
  - Note: `SkellyASIO64.dll` builds **even without** the Steinberg ASIO SDK thanks to its ABI-compatible `IASIO` header, and `SkellyConsole.exe` builds immediately with WASAPI + Simulated 8x8 Interface mode. Pass `-DASIO_SDK_DIR=C:/SDKs/asiosdk` to also enable hardware ASIO device support in JUCE.

### Quick Build
```bat
scripts\build_windows.bat
```
Or manually:
```bat
cmake -B build -G "Visual Studio 17 2022" -A x64 -DASIO_SDK_DIR="C:/SDKs/asiosdk"
cmake --build build --config Release --parallel
```

Outputs:
- `build\SkellyConsole_artefacts\Release\Skelly Console.exe`
- `build\Release\SkellyASIO64.dll`

### Registering the Virtual ASIO Driver
Run **`scripts\register_driver.bat`** as Administrator (runs `regsvr32 /s SkellyASIO64.dll`).
1. Launch **Skelly Console** and select your real hardware ASIO interface (or Simulated 8x8 Interface) under **AUDIO**.
2. Open **FL Studio** → *Options → Audio Settings* → select **Skelly Console** as your ASIO device.
3. Load your VST3 vocal chain (e.g., Skelly Vox, SkellyTune, EQ, compressor) in `INSERTS` on Channel 01, and arm `Skelly In 1` in your DAW mixer.

To uninstall the virtual driver, run **`scripts\unregister_driver.bat`** as Administrator.

## macOS Roadmap
All JUCE host code (`src/`), VST3 rack management, session serialization, and Skelly UI are cross-platform. Supporting macOS only requires adding a `CoreAudio AudioServerPlugIn` (HAL virtual driver) in `driver_mac/` targeting the same `SkellyBridgeProtocol.h` ring-buffer layout.

## Optional: Photorealistic Blender Cycles Hardware Assets (V6.0)
`SkellyLookAndFeel` uses a hybrid hardware renderer:
- Out of the box, it renders a 3D-lit dark-metal UI with GPU-accelerated **JUCE 8 Direct2D** and a pre-baked cached chassis background.
- To upgrade the knobs, master wheel, fader caps, hex screws, and anodized chassis grain with **Blender Cycles** renders, run:
  ```bat
  scripts\render_assets.bat
  ```
  This executes `tools/blender/generate_skelly_hardware.py` in headless Blender and outputs 128-frame PNG filmstrips into `assets/hardware/`, which `SkellyConsole.exe` loads automatically at launch.

## Windows UI preview

The app preview uses the existing JUCE mixer and simulated interface. The input rack scrolls instead of shrinking insert controls, the monitor section stays pinned, and the UI separates print effects from monitor-only effects. Effects slots accept Enter/Space and Shift+F10 for options. The preview executable is unsigned, does not install/register the virtual driver, and is not proof of FL Studio or real interface compatibility. The preview build publishes a temporary workflow artifact, not a release.

### Compact, silent startup (1.1)

The initial window is 680 × 410 and remains resizable. It uses the Skelly pixel emblem and its sampled green. All eight print slots are kept in a 2-column grid when compact. Audio stays off at startup and after session restoration. Choose **Audio → Enable hardware input** to open a real input device, **Start simulated input** for the test tone, or **Stop audio** to close both. The preview is built without the separate ASIO bridge or the optional Steinberg SDK.

### Studio layout (1.2)

The 700 × 565 launch view gives two input channels, an Add Mic / Add Line bay, and the pinned monitor output distinct positions. Smaller windows still work. Insert lists show loaded effects and one add slot, with per-channel gain, 80 Hz HPF, polarity, monitor pan, mute and headphone FX. Monitor calibration FX and a stereo sample-peak meter are separate from the print path. Add Mic / Line names the next strip; it does not change hardware mode or phantom power. Audio remains off at launch.

### Hardware-style top panel (1.3)

The compact session starts with **Mic 1 (Vocal)** and **Line 1 (Instrumental)**. These are strip names, not hardware input modes or phantom-power settings. The recessed **Interface** display in the center of the top bar is clickable: choose the actual hardware interface or simulation there, and see the sample rate and buffer size when active. The interface remains off at startup. Only the old untouched default pair is renamed on automatic session restore.

### Night finish (1.4)

Near-black rack panels, recessed metering, and understated status lights keep the studio layout readable in dim rooms. Windows 11 can match the native caption and border to the console; older systems use their normal frame where unsupported, and Windows high-contrast mode retains its system frame. The compact layout, initial input roles, and opt-in audio start are unchanged.
