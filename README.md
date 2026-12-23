# Diteb's Micro Improvements

A small Geode mod for **Geometry Dash 2.2091** / **Geode 6.1.0** with two things in it:

1. **Pause Stats** — the pause menu stats from
   [PauseStats](https://github.com/Jotabelike/PauseStats) by *XJotaBeLikeX*, ported to the
   current Geometry Dash version (not as a fork, the code lives here now and is updated for
   2.2091).
2. **Real audio controls** — *Menu Music* becomes a volume slider instead of a checkbox, and
   *Music*, *SFX* and *Menu Music* can all be set to an exact percentage (with decimals) by
   typing it.

---

## What it changes

### Pause menu stats (ported)

Attempts, jumps, completions (normal and practice separately), object count, checkpoints
(platformer), next secret key progress, device, gamemode, level id and song id — all shown in
the pause menu, all toggleable in the mod settings, with configurable position, spacing, size
and opacity. Every value can be clicked to copy it to the clipboard.

### Menu Music is its own volume

In vanilla Geometry Dash the main menu music simply follows the **Music** slider and can only
be turned on or off with a checkbox.

* The checkbox is **removed** from the main menu settings (the "turn menu music off" switch
  Geometry Dash keeps in its save file is cleared automatically).
* In its place there is a **Menu Music slider** — in the same settings, nowhere else.
* The menu music volume is stored separately, so **it no longer depends on the Music slider**.
  Music only controls level songs (and song previews), Menu Music only controls the menu track.

### Exact percentages

Next to the *Music* and *SFX* titles (in the main menu settings) and above the sliders in the
pause menu, there is a small cyan field with the current value — for example `80 %` or `2.3 %`.
Click it and type straight away, no extra window:

* `0` … `100`
* decimals allowed: `2.3`, `99.9` (a comma works too: `99,9`)
* dragging a slider updates the field live, and typing updates the slider
* the value is applied as you type, and the field is tidied up (e.g. `007.` → `7`) when you
  click away

Menu Music gets the same field under its new slider.

---

## Settings

Everything from the original Pause Stats is in the mod settings (Geode mod list → settings),
plus:

| Setting | What it does |
| --- | --- |
| `Pause Stats` | turn the ported pause menu stats on/off |
| `Audio Controls` | turn the Menu Music slider + percentage inputs on/off |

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

* **XJotaBeLikeX** — author of [PauseStats](https://github.com/Jotabelike/PauseStats), the
  pause menu stats are his work, ported and adapted here for GD 2.2091 / Geode 6.1.0.
* **Diteb** — Menu Music slider, percentage inputs and the port itself.

If the original author wants the port taken down, it will be removed.
