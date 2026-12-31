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
  and typing moves the slider to the typed value. The drag itself is reported by the
  `SliderTouchLogic` hook, so the field follows the thumb in *every* layer (main menu settings
  and pause menu) and not only where the game happens to call the slider handler
* the value is applied as you type, and the field is tidied up (e.g. `007.` -> `7.00`) when you
  click away

Menu Music gets the same field under its new slider.

### AML to CML converter

The pause menu gets an **AML to CML** button. The window it opens **belongs to the pause menu**:
it is drawn over it, it moves with it, Escape closes the window (not the level) and the window
is simply gone once the level is resumed - no loose popup on top of the game.

It is styled like the web version of the converter: dark cards, a dashed drop zone, one row per
macro:

* **Open files** - Windows file picker, `.aml` filter, several files at once are fine. The
  folder the files came from is **remembered**, so the next time the window opens it lists the
  `.aml` files of that folder directly, without browsing again.
* **Folder** - opens the macro folder in Explorer.
* **Settings** - a collapsible panel with frame offset, clean releases and the macro author
  (the same settings as in the mod settings page, changeable right there).
* a row per macro: click it to convert just that one, the row shows `new` / `converted`,
* **Convert all** converts the whole list and shows the first error if something fails.

Folders (the full path is shown in the window and logged on start):

| Folder | What for |
| --- | --- |
| the folder chosen with **Open files**, or `<save dir of the mod>/aml` by default | the `.aml` macros are read from here |
| `<save dir of the mod>/output` | the converted `.cml` files are written here |

With **Auto-convert on start** enabled, files whose `.cml` is missing or older are converted as
soon as the game starts and the result shows up as a notification in the main menu. The
conversion settings are the same as in the standalone mod: frame offset (`+1` matches xdBot
recording), removing orphan releases, and the macro author.

### A tidier pause menu

The vanilla side buttons of the pause menu can be hidden one by one (mod settings -> *Pause
Menu Buttons*):

| Column | Button |
| --- | --- |
| left, top-down | deaths (skull), markers (X), level comments, quests (scroll) |
| right | the eye (hide UI) and the options gear |

Hiding a button **does not leave a hole**: the remaining buttons of that column - the vanilla
ones and the ones other mods put there - move up to fill the gap, keeping the original spacing
and top position.

---

## Settings

The settings page is split into sections (*Audio*, *Pause Stats*, *Pause Menu Buttons*, *AML to
CML Converter*, *Converter Button*), so it is no longer one long flat list:

| Setting | What it does |
| --- | --- |
| `Volume Controls` | turn the Menu Music slider + percentage inputs on/off |
| `Pause Stats` | turn the ported pause menu stats on/off |
| `Hide Vanilla Side Buttons` | master switch for the pause menu button toggles |
| `Left 1 ... Left 4` / `Right - Eye` / `Right - Options` | which vanilla side buttons to hide |
| `AML to CML Converter` | show the converter button in the pause menu |
| `Macro Folder` | folder the converter reads from (filled in by **Open files**) |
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
