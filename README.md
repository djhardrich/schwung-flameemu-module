# FLAME for Ableton Move

Use Ableton Move to sequence **Move’s internal instruments or external MIDI gear** with [jamisonx-dev’s FLAME v0.51b](https://github.com/jamisonx-dev/fire-cfw-standalone-public), running as a [Schwung](https://github.com/charlesvestal/schwung) takeover tool. No Akai Fire or firmware flashing is required.

**Shift + Step 4** switches between **USB** (default) and **Move**. FLAME sends MIDI; the selected instrument makes the sound.

FLAME has 24 drum and 8 melodic tracks, up to 128 steps per track, and 32 patterns. It also has note, chord, drum, performance, fader, song and MIDI controller views.

**Status:** The ARM64 module and UI have been tested together under QEMU, not yet on a physical Move.

[Install](#install-with-schwung-module-manager) · [Launch](#launch-flame-on-move) · [First pattern](#play-your-first-pattern) · [Shortcuts](#move-controls) · [Step editing](#edit-steps-and-tracks) · [Live playing](#play-and-record) · [Patterns and songs](#patterns-and-songs) · [MIDI controls](#faders-and-universal) · [Paint](#paint) · [Backups](#saves-and-backups)

## Install with Schwung Module Manager

1. Install [Schwung](https://github.com/charlesvestal/schwung#readme) on your Move. Connect your computer and Move to the same network.
2. [Build the module](#build-the-module) on your computer. Keep **`dist/flameemu-module.tar.gz`** compressed. The [GitHub release](https://github.com/djhardrich/schwung-flameemu-module/releases/latest) is source-only; neither GitHub’s source archive nor **From GitHub URL** installs this module.
3. Open [Schwung Module Manager](http://move.local:7700) and go to **Modules → Install Custom Module → From Tarball**. If `move.local` doesn't resolve, use **Global Settings → System → Web Manager** on Move to find its IP address or QR code.
4. Select `flameemu-module.tar.gz` and click **Install from File**. Wait for the installation confirmation. Restart Schwung if prompted, then [launch FLAME](#launch-flame-on-move).

To update, exit FLAME with **Shift + Back** and upload the new module file the same way. Your [saves](#saves-and-backups) live outside the module folder.

### Build the module

On Debian or Ubuntu, install the ARM64 cross-compiler and build tools, then clone the port with its required FLAME submodule:

```sh
sudo apt install git make python3 gcc-aarch64-linux-gnu libc6-dev-arm64-cross binutils-aarch64-linux-gnu
git clone --branch v1.0.0 --recurse-submodules https://github.com/djhardrich/schwung-flameemu-module.git
cd schwung-flameemu-module
make -j2
```

The first build fetches the Schwung revision pinned in the [Makefile](Makefile). If you cloned without `--recurse-submodules`, run `git submodule update --init --recursive` first. Upload **`dist/flameemu-module.tar.gz`** in [Schwung Module Manager](http://move.local:7700). No SSH file transfer is needed.

## Launch FLAME on Move

1. From Move's normal screen, open **Schwung Tools** using the gesture for your [Schwung shortcut setting](https://github.com/charlesvestal/schwung/blob/cbad347cbbc36ab2856d7ed7c2321e85b470b89b/CLAUDE.md#L1514-L1551):
   - **Shift + Volume** or **Both**: hold **Shift**, touch the **Volume** knob without turning it, then tap **Step 13**. You can also press the main wheel instead of Step 13.
   - **Long Press** or **Both**: hold **Shift** and tap **Step 13** without touching Volume. A long hold recalls the last tool instead.
2. Release the controls. Turn the **main wheel** beside the display to highlight **FLAME**, then press the wheel. Wait for the pattern screen.
3. Inside FLAME, **Shift + Step 13** now focuses row 2. To see the on-device guide, press **Shift + Step 3**, turn the wheel to a topic and press to open it.

**Leave it running:** Press **Back** until you return to Move. Reopen Tools and select FLAME to resume. If FLAME was the last tool, you can also double-tap Step 13 with Shift + Volume held, or hold Shift + Step 13 in Long Press mode.

**Exit completely:** Press **Shift + Back**. In Shift + Volume mode, **Shift + Volume + wheel press** is Schwung's exit shortcut, and **Shift + Volume + Back** suspends the tool.

## Play your first pattern

Choose a destination before pressing Play. Open **Shift + Step 2 → Output**, press the wheel, turn it to select **USB** or **Move**, press again and use Back to close. **Shift + Step 4** toggles the same saved setting directly. Changing outputs releases sounding notes without stopping the sequencer.

- **Move:** Before launching FLAME, load a drum kit on Move track 1 and set its MIDI input to channel 1. Launch FLAME and select **Move**. To use a Schwung instrument responding on that channel, match its slot's **receive** channel, not its forward channel.
- **USB:** Connect a class-compliant USB MIDI instrument to Move's USB-A port. For DIN gear, connect a USB MIDI interface's MIDI OUT to the instrument's MIDI IN. Set the receiver to channel 1 and listen through the instrument or mixer.

**Routing note:** In Move mode, Move can echo incoming MIDI to USB-A. Disconnect external gear or use separate channels if you hear double notes. FLAME sends optional clock only to USB, never back into Move. If Schwung lacks MIDI injection support, the display says `USB only` when you try to switch.

1. Check that the step grid is visible. If you're in a different view, press **Loop**.
2. Press **Play**. The starter pattern sends kick, snare and hi-hat hits on notes 36, 38 and 42. Tap pads to add or remove steps.
3. Press **Right** to see steps 9–16. The 16 step buttons below the pads always show the full page of the focused row. The OLED highlights that row and marks the visible half.
4. Hold a lit step and turn knob 1 for ratchets or knob 2 for probability. Turn the wheel to adjust velocity.
5. Press **Play** to pause or resume. Press **Shift + Play** to stop and rewind.

New drum tracks default to channel 1. To send a row to a different instrument, hold its Track button and turn knob 1 to match the receiver's MIDI channel. Knob 2 changes the note. To sync an external sequencer, set it to follow MIDI clock, then toggle clock output with **Shift + Step 6**.

## Move controls

**Steps 1–16** are the small buttons along the bottom, counted from the left. **Pads** are the 32 large squares. **Tracks 1–4** are the buttons beside the pad rows, counted from the top. **Wheel** means the main encoder below the screen, not Volume. **K1–K8** are the eight knobs above the pads. For a combination, hold the first control while using the next.

### Views and navigation

| Control | Action |
| --- | --- |
| Loop | Return to the step sequencer. Press again to switch between steps and track levels. |
| Session/Note (three horizontal lines) | Note keyboard / Chord. |
| Sample (top-right dot, not Record) | Drum / Universal MIDI controller. |
| Mute | Tap for Performance / Faders. Hold for Fill without switching views. |
| Capture | Open the song editor. Press again or use Back to return. |
| Shift + Session/Note or Shift + Step 2 | Open settings. Repeat to finish an edit, go up one level or close. |
| Wheel turn / press in menus | Navigate or change a value / select or confirm. Shift makes larger adjustments where supported. |
| D-pad in menus | Up/Down scroll or adjust; Right selects; Left goes back. |
| Back | Close a menu, Paint or the song editor. Otherwise suspend FLAME. |

Paired modes remember which view you last used. For example, if Sample opens Universal, tap it again for Drum. Playback continues while you change views.

### Transport and recording

| Control | Action |
| --- | --- |
| Play | Start, pause or continue from the current position. |
| Shift + Play | Stop and rewind to the beginning. |
| Record | Arm or disarm live recording. The step grid edits directly without arming. |
| Hold Record + press Play while stopped | Count in for one bar, then record from step 1. Play or Shift + Play cancels the count. |
| Shift + turn wheel | Tempo, 40–300 BPM. Add Copy for increments of 10 BPM. |
| Shift + Sample or Copy + Loop | Tap repeatedly on the beat to set tempo. |
| Undo or Shift + Record | Undo the last pattern edit or recording take. Repeat to redo. This does not restore global settings, note maps or track levels. |

If the screen shows `ext`, FLAME is following the incoming transport clock. Start playback at the clock source. Internal tap tempo and count-in are unavailable while externally clocked.

### Every Shift + Step shortcut

These use the **small step buttons**, not the large pads. Hold Shift before pressing the step.

| Step | Action |
| --- | --- |
| 1 | Toggle song playback. Also mapped to Shift + Capture, but Schwung may reserve that for Skipback. |
| 2 | Open settings or go back one menu level. |
| 3 | Open the Shortcuts guide. |
| 4 | Switch output between external USB MIDI and Move’s internal instruments. |
| 5 | Open Tempo for editing. Release Shift, then turn the wheel. |
| 6 | Toggle outgoing MIDI clock. |
| 7 | Open Swing for editing (50–75%). |
| 8 | Tap to cycle knob banks. Hold for the roller. With a step held, switch the displayed edit page. |
| 9 | Switch between Note and Chord. |
| 10 | Toggle accent mode for new steps and live notes (velocity 127). Shift + Loop does the same. |
| 11 | Same as Step 8. Hold with a pad to roll; tapping without a pad changes banks. |
| 12 / 13 / 14 / 15 | Focus the top / second / third / bottom row without playing, muting or editing it. |
| 16 | Toggle recording quantization. This affects new recordings, not existing steps. |

## Edit steps and tracks

Move shows **four rows of eight** from FLAME's four-by-sixteen grid. A pad press focuses its row. The 16 small step buttons address all 16 columns of that row, even when the other half is off-screen. In other views the strip likewise plays or edits the focused row.

| Gesture | Result in the step view |
| --- | --- |
| Up / Down or turn wheel | Scroll one track. Hold an arrow to repeat. |
| Shift + Up / Down or Loop + turn wheel | Scroll four tracks at a time. |
| Loop + press wheel | Jump between the first drum track (T1) and first melodic track (M1). |
| Left / Right | Show columns 1–8 / 9–16 of the current page. The brighter arrow and the line above the rows show the visible half. |
| Shift + Left / Right | Previous / next 16-step page, from 1–16 through 113–128. |
| Press wheel | Toggle audition so you can hear notes while editing. |
| Tap a pad or step | Add a hit or remove a lit hit. Hold a lit hit for about 0.4 seconds to inspect it without removing it. |
| Shift + lit **pad** | Cycle accent, soft and normal velocity. |
| Copy + pad or step | Set this track's last step. Steps beyond it are hidden, not erased. |
| Delete + pad or step | Clear that hit without toggling an empty step on. |

**Example: a 32-step loop.** Press Shift + Right to reach page 2. Focus a row with Shift + Step 12–15, release Shift, then hold Copy and tap Step 16. That track now ends on step 32. Other tracks keep their own lengths.

### Hold one or more steps

Keep the pads or step buttons down while turning controls. Changes apply to all held steps. Moving to another page, track window or pattern ends the edit.

| Control | What changes |
| --- | --- |
| Wheel | Velocity 1–127. Hold the step **first**, then add Copy for increments of 10. |
| K1 | Ratchet: 1–4 hits per step. |
| K2 | Chance: 25%, 50%, 75% or 100%. |
| K3 | Pitch on a melodic track. |
| K4 | Timing in 1/128-step units, up to half a step early or late. Hold the step **before** adding Shift for increments of 8. |
| K5 | Condition: loop ratios, first/not first, fill/not fill. Hold Mute during playback to trigger fills. |
| K6 | CC value for this step. On a note track, first assign a lock CC with Track + K3. |
| K7 | Chord shape on a melodic track. |
| K8 | Gate: 25%, 50%, 75%, 95%, tie or slide. Tie holds into the next note; slide overlaps it. |

### Track buttons and levels

| Gesture | Action |
| --- | --- |
| Tap Track / Shift + tap Track | Mute or unmute / add or remove a solo. Release Track before Shift. |
| Hold Track | Inspect the row without muting it. Hold through the knob turn. |
| Track + wheel | Adjust volume across patterns without rewriting note velocities. |
| Track + K1 / K2 | Set MIDI channel / note. K2 sets the CC number on a CC track, or the pitch for new steps on a melodic track. |
| Track + K3 | Choose the CC to send immediately before notes with a K6 value. |
| Track + K4 | Nudge all hits on the track in this pattern, including other pages. |
| Track + Shift + K4 | On a drum track, turn left for notes or right for CC. Hold Shift before the first turn. |
| Delete + Track, Track + Delete or Track + Copy | Clear the row in this pattern. Length, channel and note remain. |
| Loop again from steps | Show levels. Tap a column to set a row's volume or use K1–K4 for fine adjustment, top to bottom. |

**Free knobs:** With nothing held, K1–K4 use the current bank and K5–K8 mirror them. Bank 1 starts with swing on K1. Set assignments under **Settings → Knobs**. Each of the four step banks remembers its own track window. Initially they show T1–T4, T5–T8, M1–M4 and M5–M8.

**Roller:** In the step view, choose Left for all tracks or Right for only the pressed row. Hold Shift + Step 11, then hold a large pad. From left to right the eight lengths are **1 bar, 1/2, 1/4, 1/8, 1/16, 1/32, 1/48 and 1/64**. Once the pad is down you can release the shortcut. Release the pad to return to the uninterrupted play position.

## Play and record

Choose a live view, arm Record and start playback. The large pads respond to velocity. The small step buttons use the configured pad velocity. Record again to finish the take. **Shift + Step 16** changes whether subsequent hits snap to the grid.

### Note and Chord — Session/Note

**Note:** Turn the wheel to choose M1–M8. Hold Copy and turn the wheel to set that track's MIDI channel. Each column moves up a semitone; each row above is five semitones higher. **Up/Down** changes octave, as does **Shift + Right/Left**. Notes played together can record as a chord of up to four notes. The last pitch played becomes the pitch for newly entered steps on that track.

**Chord:** Tap Session/Note again. Switch between the two halves with Left and Right.

| Area | How to use it |
| --- | --- |
| Left, rows 1–2 | Tap the miniature piano to set the root. Shift + pad selects a scale: row 2 has scales 1–8, row 1 has 9–16. |
| Left, top row, pads 1 / 4 / 8 | Lower the chord octave / cycle inversions / raise the chord octave. |
| Left, row 3 | Eight custom chord slots. Tap to play. Hold a slot, press Right, play up to four keys, then release the original pad to save. Shift + hold a slot for 0.4 seconds to clear it. |
| Left, bottom row | Play a triad. Shift + pad adds the scale's seventh. |
| Right, all four rows | Each row is a scale keyboard. Up/Down moves strip focus when nothing is selected. |

To route a keyboard or the chords, hold **Copy** and tap a pad in that section. Release Copy. Turn the wheel for MIDI channel, use Up/Down or Shift + Left/Right for octave, then press the wheel to finish.

### Drum — Sample

Each visible half contains two 4×4 drum groups, numbered from the bottom left within each group. **Left/Right** selects the pair; **Down/Up** or **Shift + Left/Right** selects groups 1–4 or 5–8. The eight groups default to channels 1–4 twice, starting at note 36.

- **Copy + pad** selects a group. Release Copy, then use **K1 or the wheel** for channel and **K2** for its first note. Press the wheel to finish.
- **Top Track button** toggles 16 Levels: hit a pad first, then use its whole group to play that note at 16 velocities.
- Recording uses the track matching the note and channel, or assigns an unused drum track. `no track` means there was no free track for that hit.

## Patterns and songs

### Change or copy patterns

In the step view, **hold Loop, then tap Left/Right** for the previous/next pattern. Changes happen immediately when stopped or at the next bar while playing. In song playback this moves between song slots.

- **Pick by number:** Choose the visible half first. Hold Loop and an arrow until the picker appears. The top row represents patterns 1–16 and the second row 17–32. Tap a pad, or use Up/Down to focus the row and the step strip to reach all 16 columns.
- **Duplicate:** Hold **Loop first**, add **Copy**, then tap Left or Right. This overwrites the adjacent pattern. Pressing Copy before Loop would tap tempo instead.

### Perform and chain — Mute

Tap **Mute** for Performance. Use **Left** for tracks and **Right** for patterns. Up/Down moves the step strip's focus.

| Pad row | Left: tracks | Right: patterns |
| --- | --- | --- |
| Top | M1–M8 | 25–32 |
| Second | T17–T24 | 17–24 |
| Third | T9–T16 | 9–16 |
| Bottom | T1–T8 | 1–8 |

- **Track pads:** Tap to mute. Shift + tap starts or adds to a solo. Tap a soloed track to remove it, or Shift + tap it to end all solos. During a solo, hold another track to hear it temporarily.
- **Choke groups:** Hold Copy and turn the wheel to choose group 1–8. Copy + tap tracks to add or remove them. A hit cuts off other notes in the same group.
- **Track buttons:** 1 clears mutes and solos; 2 mutes all. Press the same button again to restore the previous state if nothing else changed. Button 3 is unused. Button 4 cycles immediate, next-beat and next-bar mute timing.
- **Pattern pads:** Tap to queue a pattern, or hold Copy and tap to jump immediately. White is current, flashing white is queued, grey is empty.
- **Build a chain:** Hold Capture and tap up to 16 pattern pads in playback order. Release Capture to loop the chain. Press the wheel to keep it in an empty song. A plain pattern selection ends the chain.

### Edit a song — Capture

There are eight songs, each with up to 16 slots. Press **Capture** to edit. Use Left/Right for the two halves and Up/Down for strip focus.

1. On the **bottom right**, pick a song (1–8).
2. On the **top row**, tap a slot. Shift + tap removes it and closes the gap.
3. On **row 2** select pattern 1–16, or on **row 3** select pattern 17–32.
4. On the **bottom left**, choose 1–8 bars for that slot. Repeat for more slots.
5. Use **Shift + Step 1** to enable song playback. Shift + Play, then Play starts at slot 1. Press Capture or Back to leave the editor.

## Faders and Universal

### Faders — tap Mute again

Each row controls one MIDI CC. Tap a column for a coarse value or turn K1–K4 for fine adjustment. Use the wheel or Up/Down to scroll; Shift + Up/Down moves four rows. Tap a Track button to resend its value, or tap the empty row's button to add a fader. **Shift + Track** removes one. Hold Track and turn **K1** for CC number or **K2** for MIDI channel.

### Universal — tap Sample again

Use **Up/Down** or **Shift + Right/Left** to move through eight controller pages. Left/Right selects a half. Empty pages send nothing until you assign controls.

| Hold Copy and… | Then, while still holding Copy… |
| --- | --- |
| Tap a pad or Track button | K1 selects type, K2 channel, K3 note/CC/program, K4 on value or velocity, K5 off value. Set type to Off to clear. Tap again to audition. |
| Hold a source pad and tap another pad | Copy the assignment to the destination. |
| Turn a knob or the wheel | The first turn selects it. K1 sets type, K2 channel, K3 CC and K4 starting value where applicable. |

Release Copy to finish. Hold Shift while selecting a pad or Track button to edit its second layer. In normal use, Shift plays that layer if assigned. Pads can send notes, latched notes, momentary or toggled CCs, one-shot CCs and program changes. Knobs support absolute or relative CC and pitch bend. **Shift + Step 8** cycles the four knob banks.

## Paint

Open **Settings → Paint**. Hold Shift, tap a colour and release Shift. Tap a pad to paint it; tap it again to erase. Tap a Track button to load a drawing or hold it for a second to save. **Shift + Delete** clears the canvas, not the saved drawings.

To recolour controls, press **Loop** for tracks, **Session/Note** for keys or chords, **Sample** for drums or Universal, or **Mute** for Performance or faders. Choose a colour and tap the target. The wheel scrolls tracks, faders, groups or pages. **Capture** returns to free drawing. **Back** exits Paint.

## Saves and backups

FLAME saves patterns and settings in two alternating files, separate from the module directory:

- `/data/UserData/schwung/flameemu-0.flash`
- `/data/UserData/schwung/flameemu-1.flash`

Back up both files if present. If you turn off **Autosave**, use **Shift + Step 2 → Save now** before exiting.

## Troubleshooting

- **The pads light up but there is no sound:** Check **Settings → Output**, the receiving instrument's MIDI channel and Track + K1 and K2 in the step view. For consecutive drum pads, open **Settings → Note Map**, set **Root Note**, then choose **Map Chromatic**. This remaps notes across patterns. Undo does not restore the old map.
- **A row sends CCs instead of notes:** Hold its Track button, add Shift and turn K4 left. Release the button before adjusting timing.
- **The wrong half is showing:** Left and Right choose eight columns within a page. Shift + Left/Right changes the whole page. In the step view a dark page may be beyond the track's length.
- **A shortcut opens Schwung instead:** Release the Volume knob before using FLAME shortcuts. Use Shift + Step 1 for song playback if Shift + Capture starts Skipback.

## Development

`make test` runs the packaged ARM64 plugin under QEMU and loads the UI through Schwung’s callback loader. It requires Node.js, `qemu-user` and the ARM64 cross-toolchain above. It checks both MIDI destinations, switching with held notes, USB-only hosts, CCs, clock, note-off retries and silent plugin audio. It also exercises navigation, step editing, transport, suspension and save/reload. OLED captures are written to `build/*.pbm`.

The port builds against [FLAME’s custom sequencer and emulator](https://github.com/jamisonx-dev/fire-cfw-standalone-public/tree/12a17859d59683dc57f0255adb8fcbcc7db6a9a1) and [Schwung’s plugin API](https://github.com/charlesvestal/schwung/blob/cbad347cbbc36ab2856d7ed7c2321e85b470b89b/src/host/plugin_api_v1.h). Schwung handles MIDI and the Move hardware. Fire-specific USB identities, firmware updates and dedicated DAW/host ports are not part of the port. This repository contains no stock Akai firmware, code or extracted graphics.

## License

The original Move port, build scripts, tests and documentation in this repository are licensed under the [GNU General Public License, version 3](LICENSE) (`GPL-3.0-only`).

That license does not cover the [upstream FLAME submodule](https://github.com/jamisonx-dev/fire-cfw-standalone-public/tree/12a17859d59683dc57f0255adb8fcbcc7db6a9a1). Its pinned revision has no published redistribution license. The compiled module contains FLAME code, so this repository publishes the port source, not a prebuilt module. [Schwung](https://github.com/charlesvestal/schwung/blob/cbad347cbbc36ab2856d7ed7c2321e85b470b89b/LICENSE) is MIT-licensed.
