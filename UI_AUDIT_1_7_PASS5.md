# Skelly Console 1.7 · Pass 5 visual audit & performance pass

Baseline: Pass 4 Windows JUCE renders. All required constraints remain intact (compact dark faceplate, **Mic 1 (Vocal)**, **Line 1 (Instrumental)**, centered interface selector, audio off by default, Skelly Green default + 3 click-to-cycle emblem themes, `777 × 627` layout, direct real-interface selector without test tone menu entries, and WASAPI without virtual ASIO claims).

## 20 visual weaknesses fixed

| # | Weakness observed | Fix |
|---|---|---|
| 1 | `Monitor` panel top sat higher than `01 Mic`, `02 Line`, and `INPUT EXPANSION`. | Added a full-width slim rack-header bar so all 4 modules align at the exact same top and bottom Y coordinates. |
| 2 | Glowing horizontal underline bars under active buttons felt cluttered. | Removed bottom lamps; active keycaps now use a clean full-cap illuminated wash with crisp tinted border. |
| 3 | Vertical colored bar before `Mic` / `Line` inside strip headers looked stray. | Removed the bar; colored `Mic` / `Line` role labels sit directly beside the strip index. |
| 4 | Left accent bars inside `+ Mic` / `+ Line` buttons looked disconnected. | Removed the bars; uniform anodized keycaps feature centered colored `+` glyphs and clean labels. |
| 5 | 4-wedge checkered/bow-tie knob sheen looked busy. | Replaced with a smooth single-color matte anodized aluminum dome cap, subtle chamfered rim, and crisp luminous pip. |
| 6 | Hex-nut/cogwheel above `Add a strip` didn't match brand identity. | Replaced with a sleek vector inline/outline **Skelly crest** icon (`drawSkellyCrestOutline`). |
| 7 | Default JUCE popup menus looked boxy and flat next to the console faceplate. | Custom-painted rounded dark glass popup menus with brushed grain, pill highlights, vector checkmarks, submenu chevrons, and tracked uppercase headers. |
| 8 | `Scan VST3` locked the label to one format and felt cramped. | Renamed concisely to **`Scan`** (`62px`, tooltip notes VST3 and enabled formats). |
| 9 | `DSP OFF` box was shorter vertically (`24px`) than `Scan` / `Setup` (`27px`). | Locked `Session`, `Undo \| Redo`, `DSP`, `Scan`, and `Setup` onto a uniform `27px` baseline. |
| 10 | `01` / `Mic` spacing felt loose after removing the vertical separator bar. | Tightened horizontal gap to `37px` for cohesive header typography. |
| 11 | Idle `Pre` meter glow blended with its border slightly. | Darkened recessed trough and balanced unlit cell contrast. |
| 12 | `L` / `R` peak mini-readouts lacked crisp separation before numbers. | Aligned column spacing (`L   ` / `R   `) cleanly beneath `dBFS`. |
| 13 | `AUDIO OFF` pill padding looked slightly tight. | Balanced vertical placement with the bottom `-60` meter tick inside the peak bay. |
| 14 | `Stereo L/R` output pair box looked flatter than `Trim` / `Fader` OLEDs. | Upgraded to beveled recessed glass (`drawGlass(..., false)`). |
| 15 | `Bypass` disabled state looked faint and inconsistent. | Softened disabled keycap dimming while keeping typography crisp. |
| 16 | `+ Mic strip` / `+ Line strip` labels felt wordy in the expansion bay. | Shortened cleanly to centered **`+ Mic`** / **`+ Line`**. |
| 17 | Occupancy pips below `6 free slots` sat too tight against the caption. | Adjusted vertical spacing between text and glowing pill pips. |
| 18 | `HEARD ONLY` label inside `Cue FX` looked slightly dim. | Increased opacity (`0.90f`) and bolded at `8.8f` for crisp readability. |
| 19 | `Undo \| Redo` stroke weight looked heavier than `<` / `>` rack chevrons. | Harmonized stroke weight (`1.55f`) across console icons. |
| 20 | Default JUCE horizontal scrollbar thumb felt flat against the dark rack. | Custom-styled rounded scrollbar thumb with subtle theme-accent hover state. |

## 20 additional improvements & performance optimizations

1. Change-guarded telemetry updates in `TopBarComponent` (`dspLabel`, `audioButton`, `undoButton`, `redoButton`).
2. Change-guarded telemetry updates in `ChannelStripComponent` (`gainValueLabel`, `faderValueLabel`, `monitorButton`, `fxBank`, `latencyLabel`, `scribbleStrip`, `hpf`, `polarity`, `mute`).
3. Change-guarded telemetry updates in `MasterSectionComponent` (`levelValueLabel`, `bypassButton`, `monoButton`, `dimButton`, `muteButton`, `peakReadout`, `leftReadout`, `rightReadout`, `ceilingReadout`, `routingBox`, `dawStatusLabel`, `globalDelayLabel`).
4. Change-guarded `rackStatus` / `rackLeft` / `rackRight` updates in `MainComponent`.
5. `AudioEngine::scanVst3Plugins()` now skips non-existent plugin directories up front.
6. `scanVst3Plugins()` uses `dontRescanIfAlreadyInList = true` so already-cached plugins are skipped immediately.
7. Skips rewriting `vst3_cache.xml` and rebuilding `knownPlugins` when plugin count is unchanged.
8. Added `MONITOR BUS` right-aligned rail label above the Monitor module balancing `Input rack 2/8`.
9. Full-width slim rail bar uniting rack status, `<`/`>` chevrons, and `MONITOR BUS`.
10. Custom `drawPopupMenuBackground` with rounded bezel, subtle brushed grain, and top specular line.
11. Custom `drawPopupMenuItem` with theme-tinted rounded hover pill and crisp state styling.
12. Custom vector checkmark and submenu chevron inside popup menus.
13. Custom uppercase tracked `drawPopupMenuSectionHeader` in theme accent.
14. Custom `getIdealPopupMenuItemSize` for roomy, consistent `27px` menu rows.
15. Custom `drawSkellyCrestOutline` vector emblem matching brand silhouette with hollow eyes, nose triangle, and jaw ticks.
16. Single-color smooth dome knob gradient with subtle uniform outer grip edge.
17. Illuminated active-keycap wash with subtle top catchlight and themed perimeter border.
18. Glowing pill-style occupied pips inside the `INPUT EXPANSION` bay.
19. Generic `Scan Plugins...` / `Load Plugin...` wording in menus so future plugin formats fit naturally.
20. Consistent `27px` TopBar control height and tighter `202px` right group giving balanced breathing room around the centered interface pill.

## Verification

- Release x64 build (`CMake` + `Ninja` + `MSVC 19.51`, `SKELLY_BUILD_VIRTUAL_ASIO=OFF`) succeeded with zero errors.
- `Skelly Console.exe --ui-smoke-dir` exited `0`; all 11 PNG captures visually inspected (`default`, `amber`, `slate`, `125%`, `150%`, `minimum`, `compact-eight`, `rack-paged`, `wide`, `restored-controls`, and `interface-simulated`).
- Note: WASAPI only; no virtual ASIO driver or FL Studio routing is claimed as supported.
