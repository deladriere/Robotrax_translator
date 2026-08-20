# Robotrax IPA Translator

**Version 1.2** — A browser-based tool that converts English text into IPA, maps IPA to Robotrax / Votrax SC-01 phonemes, and sends the sequence as MIDI notes to a connected synth or exports it as a `.mid` file.

**Live page:** https://deladriere.github.io/Robotrax_translator/

![Robotrax IPA Translator interface](interface.png)

## What It Does

- Converts typed text to an approximate IPA transcription.
- Maps IPA symbols to Robotrax / Votrax SC-01 phoneme tokens.
- Shows consonants as blue badges and vowels as red dropdowns (for quick vowel swapping).
- Builds per-phoneme controls for:
  - duration (ms)
  - velocity
  - chromatic pitch note (MIDI channel 2)
- Includes a **Piano Roll** editor from C1 to C5: drag SC-01 phonemes from the palette into a timed grid, move blocks left/right for timing, up/down for chromatic pitch, and drag their right edge to set duration. Moving a block to a new pitch row auditions it when a MIDI device is connected.
- Sends the phoneme sequence over Web MIDI, one note per phoneme.
- **Download MIDI** saves a Standard MIDI File (`Robotrax.mid`) for use in a DAW; no MIDI device is required. Export uses the same per-phoneme duration, velocity, channel-2 pitch note, and selected MIDI tempo as the on-screen controls.

## Project Structure

- `index.html`: single-file app (UI, mapping tables, MIDI logic, controls).

## How To Run

1. Open `index.html` in a modern browser with Web MIDI support (Chrome/Edge recommended), or visit the live page: https://deladriere.github.io/Robotrax_translator/
2. Connect your MIDI output:
   - Click **Connect MIDI Device**
   - Select your output device in the dialog
   - Click **Connect**
3. Type text in the input field.
4. Optionally adjust phoneme duration/velocity/pitch controls.
   - Set **MIDI tempo** before loading a file. Changing it afterward automatically re-times the last loaded MIDI file.
5. Output the sequence:
   - Click **Send MIDI Notes** (requires a connected MIDI device).
   - Or click **Download MIDI** to save `Robotrax.mid` (works without a device).
   - Or use the keyboard shortcut below for live send.

## Keyboard Controls

- `Space`: send/play the phoneme MIDI sequence.
  - Works when the text input is **not focused**.
  - If the text input is focused, Space inserts a normal space character.

## Notes On Mouse-Free Use

- Playback itself can be launched with `Space`.
- Initial MIDI connection currently uses a click-based device picker dialog, so full mouse-free setup is not fully implemented in the current UI.

## Implementation Notes

- The app includes two conversion stages:
  - `textToIPA(...)`: dictionary + simple fallback rules.
  - IPA to SC-01 mapping via `ipaToSC01`.
- During MIDI send:
  - MIDI channel 1 carries SC-01 phoneme notes and CC1 inflection.
  - MIDI channel 2 carries equal-tempered chromatic pitch notes.
  - The pitch Note On is sent before the phoneme Note On; matching Note Off messages follow after the phoneme duration.
- Direct Score uses musical note markers: `nC3`, `nF#3`, or `nBb2` set the following pitch; bare `n` restores E4 (MIDI note 64). Markers persist until changed or reset.
- Direct Score pauses use `,` for PA0 and `.` for PA1. For an exact musical pause, use a duration marker around it—for example, `d120 , d` makes a 120 ms pause and then restores normal phoneme durations.
- MIDI file export writes both channels into a single-track SMF and uses the tempo shown in the MIDI rail.
- MIDI import reads the Robotrax channel 1/2 format. The tempo box overrides the file tempo and re-times the last loaded file when changed.
- Zero-length PA0 stop markers are removed during import. Only actual silent gaps become timed Direct Score pauses.
- When pitch and phoneme notes share a timestamp, channel-2 pitch is applied first.
- A `PA0` phoneme is inserted between words for separation.

## Kraftor routing

The current Kraftor Robotrax host forwards incoming MIDI without channel
remapping. Direct USB connection to Robotrax uses channels 1 and 2 normally.
When routing through the current Kraftor firmware, set Kraftor to `MIDI OMNI`
so it does not filter out channel 2. A future Kraftor update can map external
channels `n` and `n+1` to Robotrax's fixed internal channels 1 and 2.
