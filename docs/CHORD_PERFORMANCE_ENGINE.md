# Chord Performance Engine — initiative plan

Status: design / scaffolding; no firmware behavior has changed yet.

## Goal

Make CoralFlower a more expressive chord instrument while preserving its synth, sequencer, note-routing, and standalone FM-1 playability. Use the Novation Launchkey 37 MK4 as the primary extended controller, connected through a CME USB MIDI host/router to the FM-1 TRS MIDI input. The FM-1's 27 physical note keys must remain a complete compact performance surface.

## Non-goals for the first iteration

- No wholesale MIDI latency branch merge; measure upstream first.
- No replacement of Top / Top Lock / Side / Side Lock algorithms.
- No new standalone sequencer, additional hardware, or mandatory desktop companion.
- No assumption that external MIDI pads/encoders already have the proposed channel/CC mappings.

## Architecture

1. **Input mapping:** Decode physical FM-1 note keys and external MIDI note/CC messages into semantic performance events, respecting message source and MIDI channel. Avoid hijacking normal Direct/Roots/FM-1 Keys modes.
2. **Harmony model:** Track tonic, scale, degree, chord quality, extensions, selected root, modifier/latch state, and whether pad selection is audible.
3. **Voicing:** Generate note sets with inversion, spread, register, and minimum-motion / common-tone-aware voice leading.
4. **Performance articulation:** Trigger full chords, play independent melody notes, mapped strum tones, and eventually tempo-synchronized patterns.
5. **Output:** Feed existing synth and MIDI paths; track note ownership across physical keys, TRS/USB/BLE inputs, sequencer, held chords, and articulation; avoid double Note Ons or stuck notes.

## Initial proposed control scheme (subject to hardware testing)

### Launchkey 37 MK4 via CME -> TRS MIDI

- Keyboard: normal chromatic notes by default; later optional scale correction, chord-tone mapping, or bass split.
- First seven pads: degrees I–VII; one pad: hold/latch.
- Eight remaining pads: harmonic quality/extensions/inversion functions.
- Encoders: voicing, spread, tension, bass, strum, pattern, dynamics, expression.
- Map pads and encoders to **dedicated MIDI channels and CCs** in a controller custom mode; do not let these messages also play notes or edit sound parameters.
- Proposed starting convention: CH1 keyboard, CH2 pad chord selection, CH3 modifier pads, CH1 CCs for controls. Verify against current channel configuration and Launchkey routing before committing IDs.

### FM-1 physical keyboard

- Compact Performance algorithm alongside existing algorithms.
- First 7 white keys select scale degrees; remaining 9 white keys articulate selected harmony; black keys provide modifiers/hold.
- Physical key locations and ergonomics must be tested before finalizing assignments.

## Increment 1: functional vertical slice

1. Add an opt-in Performance mode/configuration with safe defaults. Standard algorithms remain unchanged.
2. Define a pure, host-testable performance state machine with semantic input events.
3. Decode external controller commands and physical compact-mode commands into the same event model.
4. Support seven diatonic chords, selected chord quality, a simple 4-note voice, and chord trigger vs silent-select toggle.
5. Preserve independent melody notes, velocity, note-off ownership, and panic/all-notes-off behavior.
6. Build host tests covering channel filtering, held chords, switching harmony, duplicate notes, device disconnect/source loss, and rapid Note On/Off.

## Increment 2

- Smart voicings: auto inversion, minimum movement, drop-2/spread, registers.
- Chord variants: seventh/ninth/sus/borrowed options with predictable modifier precedence.
- Scale-aware melody and chord-tone keyboard modes.

## Increment 3

- Clocked patterns: strum, arp, pulse, syncopation.
- Integrate articulation events with the existing recorder/sequencer where feasible.
- Presets and safe persistence/schema migration.

## Acceptance and safety

- Existing CoralFlower algorithms and user presets continue to work.
- Launchkey through CME/TRS and FM-1's own keyboard both work independently and simultaneously.
- Switching chords preserves common tones when configured; no stuck or prematurely released notes.
- No regression in TRS MIDI input latency versus upstream baseline; collect software timestamps and hardware listening tests.
- No dynamic allocation or expensive voicing search in audio ISR.
- Compile, run host tests, then flash the FM-1 and perform real controller/standalone smoke tests.

## Relevant starting points

- `firmware/src/cf_chord.c`, `firmware/src/cf_chord.h`: current pure chord model.
- `firmware/src/cf_out.c`: MIDI intake, queue, audio callback.
- `firmware/src/cf_ui.c`: FM-1 keys and notes-in mappings.
- `firmware/src/cf_state.h`: sound and chord settings.
- `firmware/src/cr_midi.c`: MIDI channel translation and transport.
- `firmware/src/midi_uart.c`: TRS MIDI DMA parser.

The original low-latency branch and draft integration PR #2 remain separate. Do not merge them as part of this initiative without a fresh latency measurement.
