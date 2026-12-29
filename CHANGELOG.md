# Changelog

## 0.4.1
- Fixed: when the screen changed between light and dark, the two lines over the keys kept their old colour, so the title
  could not be read on a dark screen.
- New picture for the Plugins page: `store.png` is now rendered by the real firmware on Tessera's plugin bench and is no
  longer a drawing. The README says which picture is which.
- `preview.yaml` shows one tile over the whole page, with all twelve presets.

## 0.4.0
- A key answers at once: it lights under the finger, and a preset or the power key shows what was asked for ("Starting …")
  until Home Assistant says the speaker agrees. The ST Reborn player asks a speaker in standby only once a minute, so
  the tile used to show "Off" for up to a minute after a key on a sleeping speaker.
- A few seconds after a command Home Assistant is asked to read the speaker again (`homeassistant.update_entity`).
- Two settings for colour: the number tabs (one colour of the look, or a colour for each preset) and the key that plays.
- Needs Tessera plugin API 0.31 (the keys that light when pressed).
- Marked as developed with AI help (`attributes: [ai-developed]`).

## 0.3.0
- The number of a preset sits in a tab in the top left corner of its key, and the name can take two lines.
- On a wide, high tile (the 10-inch screens) all twelve presets show at once, and the key that switches the page is left out.

## 0.2.0
- The presets are found by their number in the player's source list ("1: Name"), wherever the list has them.
- Under the keys: power, quieter, play or pause, louder, and a key that switches between presets 1-6 and 7-12.
- Over the keys: the preset that plays, what it plays and the volume. The key of the preset that plays is lit.

## 0.1.0
- First version: the tile Presets with the six preset keys of a SoundTouch running ST Reborn.
