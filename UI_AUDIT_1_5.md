# Skelly Console 1.5 · Visual audit

Baseline: the actual Windows 1.4 simulated console at 700 × 565, plus inspection of the compact component layout. The direction stays near-black anodized hardware, with the existing Skelly emblem and green. No audio engine, plug-in identity, or session format change.

## 20 weaknesses fixed

| # | 1.4 weakness | 1.5 fix |
|---|---|---|
| 1 | Emblem floated above the faceplate. | Recessed, outlined badge. |
| 2 | Spaced neon wordmark competed with live indicators. | Legible, neutral CONSOLE engraving. |
| 3 | Undo/redo resembled channel navigation. | Curved history icons, explicitly named for keyboard and assistive users. |
| 4 | DSP read as zero even when audio was off. | Explicit DSP OFF state. |
| 5 | Rate and block size were easy to miss. | Larger type in the interface inset. |
| 6 | Long device names could truncate without a way to read the rest. | Full device and timing in the interface tooltip. |
| 7 | Mic and Line took too long to distinguish down the rack. | High-contrast, color-coded type badges. |
| 8 | Trim values had no units. | Input gain explicitly reads in dB. |
| 9 | A neutral trim lit half a green arc, implying positive gain. | Bipolar arc measures departure from unity. |
| 10 | “Inserts” did not say whether effects were printed. | PRINT INSERTS labels the recorded path. |
| 11 | “No delay” could be mistaken for end-to-end device latency. | Readout explicitly refers to insert delay. |
| 12 | Cue pan was an unlabeled micro-fader. | CUE PAN text and center/L/R amount at normal height. |
| 13 | Channel mute was an ambiguous “M” and looked like a green enable. | Explicit MUTE, red text and lamp when engaged. |
| 14 | 0 dB drew a long line through the module. | Short unity index plus physical scale ticks. |
| 15 | Empty bay had a large unstructured panel. | Recessed rail and live spare-slot count. |
| 16 | Output label looked like a broken dropdown. | Fixed stereo pair readout, with Setup guidance. |
| 17 | Wide output well had two tiny meters and little calibration. | Wider stereo ladders, individually aligned L/R labels, and an actual dB scale. |
| 18 | Generic PEAK was vague. | SAMPLE PEAK with dBFS, larger digits, and real full-scale warning. |
| 19 | Quiet looked like a generic action. | DIM, with amber engaged state and tooltip. |
| 20 | After opening a session, the panel could show old values/toggles. | Restored gains, pan, output level, and monitor toggles synchronize to engine state without writing back. |

## 20 additional refinements

1. Added a separate seam between the input rack and fixed monitor module.
2. Gave rack screws a six-sided recessed socket rather than a circular dot.
3. Increased input-bay button height and separation.
4. Made overflow clear with a larger horizontal scrollbar and an explicit “scroll for more” label.
5. Added a cool physical index bar to distinguish the monitor faceplate.
6. Put DSP telemetry in its own dark inset instead of loose text.
7. Strengthened the top edge of keyboard focus with a distinct cool outline.
8. Matched tooltip colors and edges to the dark console.
9. Gave the focused popup item its own readable high-contrast text.
10. Anchored session, insert, cue, and room menus to the actual control.
11. Added an obvious hover treatment to the VST3 bays.
12. Used hollow lamps for bypassed effects so bypass isn't indicated by color alone.
13. Marked plug-in slot state and name for assistive technology.
14. Made a thinner, shorter fader-cap shadow so the cap stays readable in compact layouts.
15. Harmonized Line gain, input, and cue meters with the channel's cool tint.
16. Made quiet signals repaint at a visible segment change rather than an arbitrary amplitude delta.
17. Reserved the red meter segment for an actual full-scale reading.
18. Wrapped compact room-effects slots into two columns so they leave room for monitor level and controls.
19. Made simulation status visibly distinct without implying an active mic or connected DAW.
20. Added rename and reset guidance for editable channel labels, pan and gain controls.

### Qualification

The automated Windows pass checks seven real JUCE images: wide, compact eight-strip, minimum, default, 125% renderer scaling, restored controls, and explicit simulation. State evidence follows restored gain, fader, monitor enable, output level and mute into the actual controls. DPI image scaling is not a mixed-monitor Windows test. No physical interface, external VST, ASIO bridge, or FL Studio is exercised by these fixtures.
