# ST Reborn presets

The six preset keys of a Bose SoundTouch speaker running [ST Reborn](https://st-reborn.de), as keys on a Tessera
screen. The keys carry the names of the presets as ST Reborn has them, a tap plays one, and the one that plays is lit.
It is the Radio plugin's idea, with the speaker's own presets instead of a list of stations.

![ST Reborn presets on a 10-inch and a 4-inch screen](store.png)

On a wide screen (about 10 inches) all twelve presets fit on one tile:

![All twelve presets on one tile, each in its own colour](docs/screenshot-12-presets.png)

*The first picture is made with Tessera's plugin bench: the real firmware draws the tile, with example data. The second is a drawing of the layout; colours and details differ on a screen. Neither is a photo, and the speaker and station names are examples.*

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

## Colours

- The card of the tile has the colour you give it in the editor, as every tile has; the soft keys follow it.
- Two settings in the inspector: **Colour of the number tabs** (a colour of the look, or each preset its own) and
  **Colour of the key that plays**. Tessera lets a plugin offer colours of the look only, as a list; there are no free
  colours.

## Good to know

- The presets are the entries of the player's source list that start with their number, `1: Name` to `12: Name`.
  A preset that is not set on the speaker shows as Empty.
- A tap on a key calls `media_player.select_source` with that entry; the row at the bottom calls the player's
  `turn_on`, `turn_off`, `volume_up`, `volume_down`, `media_play` and `media_pause`.
- A speaker in standby is read by the ST Reborn player only once a minute. After a tap the tile shows what you asked
  for ("Starting …") and asks Home Assistant to read the speaker again after 4 and 14 seconds
  (`homeassistant.update_entity`), so the real state follows within seconds. If it still says Off after half a minute
  while the speaker plays, look at the player's state in Home Assistant (Developer tools, States): then the speaker
  itself reports standby.
- Tested on a Guition 4-inch screen and a Guition 10.1-inch screen, with a SoundTouch 20. Other screens are untested; if something looks wrong on yours, an issue with a photo is welcome.
- It needs a Tessera with plugin API 0.31 or newer.

## Credits

Written by [andyrichter](https://github.com/andyrichter) together with Claude, an AI assistant by Anthropic, which wrote
most of the code. The plugin says so in its manifest (`attributes: [ai-developed]`).

## A hobby project

Made in spare time and shared free as open source under the MIT License, without warranty or promised support.
