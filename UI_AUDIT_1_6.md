# Skelly Console 1.6: second Windows visual audit

Baseline: the 1.5 Windows JUCE simulation, default, minimum-size, restored-settings, and scaled renders. This is a separate list from [the 1.5 audit](UI_AUDIT_1_5.md). The default window, audio engine, project storage, routing endpoints and silent launch are unchanged.

## 20 remaining visual weaknesses fixed

1. **Meter legends were vague.** PRE identifies the after-trim, before-insert meter; the cue meter's accessible name describes the after-fader tap.
2. **Old bars could linger after stopping audio.** The input and output displays clear immediately when audio is off.
3. **A muted or disabled cue strip could still look live.** Its post-fader meter clears and wider strips spell out the cue state in the header.
4. **Short meters could look like filled slabs.** Segment gaps now shrink proportionally instead of overlapping in compact views.
5. **All custom track names looked like microphone channels.** Non-Mic/Line labels use a neutral IN badge; the badge never claims a hardware mode.
6. **Solid channel badges drew attention away from moving meters.** The same colors now appear as thin recessed tags.
7. **Pan had no useful readout at minimum width.** Inline PAN and the direction/amount remain visible while the thumb moves.
8. **Centered pan was guesswork once the thumb moved.** The pan well has a visible center detent.
9. **The narrow strip could run out of fader room with many print inserts.** Compact view uses one bounded FX bank button when more than two positions would occupy the strip.
10. **Tight paired rows were needlessly stacked.** Two compact insert positions share a row; at regular height, the original full strip presentation remains.
11. **Long plug-in names in narrow bays were hard to identify.** The full name and bypass state are available on hover.
12. **The largest output reading hid stereo imbalance.** Individual L/R sample-peak digits accompany the overall reading when the monitor panel has room.
13. **The monitor's inactive state didn't tell you where to act.** The offline display points to Setup.
14. **The output readout stayed “Main L/R” even after choosing mono.** It now distinguishes Stereo L/R from Mono to L/R.
15. **Room bypass looked clickable with nothing loaded.** It dims when no effects are present, while remaining operable if bypass was restored enabled.
16. **The minimum-width rack only said “scroll for more”.** Visible strip numbers replace that generic message.
17. **The user had to use the scrollbar to move the rack accurately.** Previous/next buttons step one strip at a time and dim at their ends.
18. **Adding an input could jump straight past the new strip to the empty bay.** The rack reveals the new strip without overshooting.
19. **Audio setup could open its menu under the wrong control.** The interface display and Setup now anchor the menu at the control you used.
20. **The audio menu advertised unsupported ASIO on the preview.** Its label now follows the actual build capability.

## 20 additional refinements

1. Added a brief peak-hold marker on the hardware-style ladders without changing DSP.
2. Rounded the meter cells and added a fine glass edge only on segments tall enough to show it.
3. Added a center-to-thumb pan trace so direction reads immediately.
4. Added end stops to the fader rail.
5. Widened the machined fader cap without changing control travel.
6. Gave keyboard-focused rotary knobs a visible perimeter.
7. Gave keyboard-focused fader caps a distinct edge.
8. Added a cool rim to hovered hardware buttons.
9. Added subtle left and bottom folds to mounted faceplates.
10. Framed the cue fader/meter assembly in its own recessed module.
11. Engraved the expansion bay label.
12. Added eight engraved occupancy ticks driven by actual input count.
13. Put plug-in physical slot numbers on wide loaded inserts.
14. Added a two-tone finish to loaded slots; empty slots still read as wells.
15. Made occupied/empty insert controls show a pointing cursor.
16. Added an explicit pointer affordance and inset telemetry badge to the hardware interface selector.
17. Recessed the monitor wheel in a separate plate with minimum and maximum markings.
18. Added a FULL SCALE warning from the actual sample peak, plus a muted-output indication.
19. Made the room FX latency text name its monitor-only scope and highlighted an active bypass in amber.
20. Made scanning feedback disclose the installed-effect count via the scan control tooltip.

The compact FX bank retains all eight original positions and opens the same slot actions. It does not reorder inserts or change what is recorded. The Windows UI smoke suite covers eight native component captures and exercises the actual rack previous/next handlers. No third-party plug-in load, physical interface, ASIO bridge, mixed-DPI desktop or FL Studio test is implied.
