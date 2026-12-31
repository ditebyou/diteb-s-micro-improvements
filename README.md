# Diteb's Micro Improvements

A small Geode mod for **Geometry Dash 2.2091** / **Geode 6.1.0** with three things in it:

1. **Pause Stats** - the pause menu stats from
   [PauseStats](https://github.com/Jotabelike/PauseStats) by *XJotaBeLikeX*, ported to the
   current Geometry Dash version (not as a fork, the code lives here now and is updated for
   2.2091).
2. **Real audio controls** - *Menu Music* becomes a volume slider instead of a checkbox, and
   *Music*, *SFX* and *Menu Music* can all be set to an exact percentage (with two decimals) by
   typing it.
3. **AML to CML converter** - AmelliaBot macros are converted to xdBot `.cml` macros from a
   button in the pause menu (ported from the standalone
   [AML to CML Converter](https://github.com/ditebyou/from-aml-to-cml) mod).

---

## What it changes

### Pause menu stats (ported)

Attempts, jumps, completions (normal and practice separately), object count, checkpoints
(platformer), next secret key progress, device, gamemode, level id and song id - all shown in
the pause menu, all toggleable in the mod settings, with configurable position, spacing, size
and opacity. Every value can be clicked to copy it to the clipboard.

### Menu Music is its own volume

In vanilla Geometry Dash the main menu music simply follows the **Music** slider and can only
be turned on or off with a checkbox.

* The checkbox is **removed** from the main menu settings (the "turn menu music off" switch
  Geometry Dash keeps in its save file is cleared automatically).
* In its place there is a **Menu Music slider** - in the same settings, nowhere else.
* The menu music volume is stored separately, so **it no longer depends on the Music slider**.
  Music only controls level songs (and song previews), Menu Music only controls the menu track.

### Exact percentages

Next to the *Music* and *SFX* titles (in the main menu settings) and above the sliders in the
pause menu, there is a small cyan field with the current value - for example `80.00 %` or
`2.35 %`. Click it and type straight away, no extra window:

* `0` ... `100`, **two decimals**: `2.35`, `99.90` (a comma works too: `99,9`)
* dragging a slider updates the field live - for every step of the drag, not just the release -
  and typing moves the slider to the typed value
* the value is applied as you type, and the field is tidied up (e.g. `007.` -> `7.00`) when you
  click away

Menu Music gets the same field under its new slider.

### AML to CML converter

The pause menu gets an **AML to CML** button that opens the converter window. It lists every
`.aml` file from the mod folder and converts them to the xdBot `.cml` format:

* **Convert** next to a file converts just that one and reports its TPS, clicks and events,
* **Convert All** converts the whole list and shows the first error if something fails,
* **Refresh** re-scans the folder, so files can be added while the game is running.

Folders (the full path is shown in the window and logged on start):

| Folder | What for |
| --- | --- |
| `<save dir of the mod>/aml` | drop the `.aml` macros here |
| `<save dir of the mod>/output` | the converted `.cml` files are written here |

With **Auto-convert on start** enabled, files whose `.cml` is missing or older are converted as
soon as the game starts and the result shows up as a notification in the main menu. The
conversion settings are the same as in the standalone mod: frame offset (`+1` matches xdBot
recording), removing orphan releases, and the macro author.

---

## Settings

Everything from the original Pause Stats is in the mod settings (Geode mod list -> settings),
plus:

| Setting | What it does |
| --- | --- |
| `Pause Stats` | turn the ported pause menu stats on/off |
| `Audio Controls` | turn the Menu Music slider + percentage inputs on/off |
| `AML to CML Converter` | show the converter button in the pause menu |
| `Button X` / `Button Y` / `Button scale` | where the converter button sits in the pause menu |
| `Auto-convert on start` | convert new `.aml` files when the game launches |
| `Frame offset` | frames added to every input (`+1` matches xdBot recording) |
| `Clean orphan releases` | drop release events for buttons that were never pressed |
| `Macro author` | written into the converted `.cml` files |

The menu music volume itself is remembered separately and is changed with its own slider.

---

## Building

Geode CLI:

```sh
geode sdk install
geode sdk install-binaries
geode build
```

or plain CMake with `GEODE_SDK` set to your Geode SDK folder. The resulting `.geode` is in
`build/`, or download the artifact from the GitHub Actions run (the workflow builds Windows
only).

---

## Credits

* **XJotaBeLikeX** - author of [PauseStats](https://github.com/Jotabelike/PauseStats), the
  pause menu stats are his work, ported and adapted here for GD 2.2091 / Geode 6.1.0.
* **Diteb** - Menu Music slider, percentage inputs, the AML to CML converter (its original mod
  lives [here](https://github.com/ditebyou/from-aml-to-cml)) and the ports themselves.

If the original author wants the port taken down, it will be removed.
