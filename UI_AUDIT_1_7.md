# Skelly Console 1.7 · Premium faceplate pass

Compared the real 1.5 and 1.6 Windows renders. The target is the calmer 1.5 look with the useful controls introduced in 1.6. The new faceplate is rendered by the actual application, not by a mockup. Rack navigation, compact print FX access, cue pan, metering, session state, routing, silent launch and the launch dimensions are unchanged.

## 20 remaining visual weaknesses fixed

| # | Weakness observed in 1.6 | Fix |
|---|---|---|
| 1 | Small print and oversized UI headings used nearly the same visual voice. | Separated product, section and technical text hierarchies. |
| 2 | The Windows renderer's fallback text could look heavy and uneven in small sizes. | Named the interface face explicitly on Windows. |
| 3 | Varying digit widths in trim, fader and peak readings made readings jitter visually. | Fixed-width numbers for live values. |
| 4 | Mic and Line were boxed like clickable buttons. | Plain engraved names with slim color marks instead. |
| 5 | Vertical and horizontal inside outlines doubled the apparent seams of each module. | Removed those secondary rack panel outlines. |
| 6 | The cue fader well was yet another full rectangular border. | Recessed it with tonal depth and only a top cut line. |
| 7 | Idle strip count repeated zero across the rack. | Show the loaded/total badge only when an insert is present. |
| 8 | Zero print latency occupied a label on every strip all the time. | Reserve the visible warning for reported nonzero insert delay. |
| 9 | The empty insert label looked like a generic full-width banner. | Compact left-aligned VST3 entry with the add symbol. |
| 10 | Adding a channel was described in the header, center and buttons with competing emphasis. | One centered action label and short Mic/Line buttons. |
| 11 | A large plus circle in the expansion bay suggested an extra button. | Replaced it with a small connector emblem separate from the two controls. |
| 12 | Spare-count text pulled attention into the center of the expansion panel. | Moved the count to the actual occupancy pips. |
| 13 | The rack header was a long uppercase status string. | Short Input rack title, compact count, and view range only when useful. |
| 14 | Audio interface status used two competing borders and highlights. | One shared glass finish with focus outline only when engaged. |
| 15 | Normal DSP and Setup glowed like active signal alerts. | Normal status is subdued; real warnings still use amber/red. |
| 16 | Source state made an extra black banner in the monitor area. | Presented it as a secondary line on the monitor faceplate. |
| 17 | “Fixed output pair” took more visual space than the actual route. | Short Output pair label and clearly separated Stereo/Mono text. |
| 18 | The overall peak wasn't dominant enough over the per-channel figures. | Larger mono-digit peak number, quieter but readable L/R values. |
| 19 | The monitor wheel sat in a large rectangular inset that wasn't needed. | Open plate with one fine baseline and retained range markers. |
| 20 | Calibration appeared to declare a fixed delay even at idle. | Keeps “Monitor only”; adds actual latency only when measured. |

## 20 finishing refinements

1. Cooler black shell with a small slate lift on the machined faces.
2. Warm white print set against cooler rails rather than a uniform gray.
3. Tighter faceplate corner radius and a brushed-metal grazing edge.
4. Finer background grain cached at resize, not on meter ticks.
5. A thin chassis bottom seam separates the frame from the rack.
6. Separated mixer and monitor with a restrained satin rail.
7. Gave the top satin rail a single broad off-center reflection.
8. Used the same optical black treatment behind the Skelly emblem and interface glass.
9. Increased the SKELLY wordmark and separated its spaced nameplate line.
10. Matched inactive and active button type through the same font rules.
11. Calmed keycap highlights and shortened toggle lamps.
12. Darkened channel label wells with a defined etched edge, preserving renaming.
13. Matched focused text editors to the dark console and accessible focus tint.
14. Refined the knob machining with finer knurl marks and an arc of reflected light.
15. Used subtler alternate marks on the knob scale so key positions stand out.
16. Gave the fader cap a steel highlight and two tactile ridges instead of four competing lines.
17. Softened the meter's normal green/cyan fill without altering warning colors or levels.
18. Trimmed dense cue vocabulary into readable title case, with Listen separated from Mute.
19. Balanced Mic and Line key sizes/spacing in the expansion bay without losing the two actions.
20. Added a 150% renderer capture beside the 125% capture to check the new type and scale.

Windows captures are from the native JUCE renderer, including active audio simulation and interactive rack paging. The DPI captures scale the renderer; they are not a mixed-DPI multi-monitor test. Physical hardware, external VST3, ASIO and FL Studio are outside this pass.
