# ST Reborn presets

The six preset keys of a Bose SoundTouch speaker running [ST Reborn](https://st-reborn.de), as keys on a Tessera
screen. The keys carry the names of the presets as ST Reborn has them, a tap plays one, and the one that plays is lit.
It is the Radio plugin's idea, with the speaker's own presets instead of a list of stations.

## Set up

1. In Home Assistant, set up the **ST Reborn** integration ([streborn-homeassistant](https://github.com/JRpersonal/streborn-homeassistant)),
   so that every speaker has a media player.
2. Add the plugin to a screen in Tessera. The screen builds once.
3. In Layout, place the **Presets** tile from the library's Plugins group, once for each speaker.
4. In the inspector, choose the tile's entity: the speaker's media player.

## What is on the tile

- Over the keys: the preset that plays, what it plays and the volume.
- The preset keys, with the number of the preset in a tab in the corner and its name beside or under it, in up to two
  lines. The key of the preset that plays is lit.
- Under them: power, quieter, play or pause, louder, and a key that switches between presets 1-6 and 7-12.
- On a wide, high tile (a 10-inch screen, from about 4x4 cells up) all twelve presets show at once, and the key that
  switches the page is left out.
- A smaller tile drops the two lines on top first, then the row at the bottom.

## Good to know

- The presets are the entries of the player's source list that start with their number, `1: Name` to `12: Name`.
  A preset that is not set on the speaker shows as Empty.
- A tap on a key calls `media_player.select_source` with that entry; the row at the bottom calls the player's
  `turn_on`, `turn_off`, `volume_up`, `volume_down`, `media_play` and `media_pause`.
- Tried on a 4-inch screen with a SoundTouch 20. Please report what looks wrong on other screens.
- It needs a Tessera with plugin API 0.26 or newer.

## A hobby project

Made in spare time and shared free as open source under the MIT License, without warranty or promised support.
