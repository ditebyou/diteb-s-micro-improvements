# v1.1.0

* The **AML to CML window is attached to the pause menu** now: it is added as a child of the pause
  layer, fades in over it, closes with Escape (without resuming the level) and disappears together
  with the pause menu.
* The converter was **redesigned** after the web version: dark cards, a dashed drop zone, a
  collapsible *Settings* panel (frame offset / clean releases / author), one clickable row per
  macro with a `new` / `converted` state, and a footer with *Convert all*.
* **Open files** - the Windows file picker with an `.aml` filter, several files at once. The folder
  is remembered in the new `Macro Folder` setting, so the window lists that folder next time
  without browsing. A *Folder* button opens it in Explorer.
* **Percentage fields now follow the slider for the whole drag** in the pause menu as well: the
  drag is reported by a `SliderTouchLogic` hook, the same mechanism the Menu Music slider uses,
  instead of waiting for the slider handler (which Geometry Dash only calls when the thumb is
  released). The field is read from the thumb, so it can not fall behind any more.
* **Hide vanilla pause menu side buttons** (deaths, markers, comments, quests, eye, options gear)
  with the new *Pause Menu Buttons* settings - and the columns are **re-flowed**, so hiding a
  button leaves no empty space (other mods' buttons in the same column move up too).
* The mod settings page is split into **sections** (*Audio*, *Pause Stats*, *Pause Menu Buttons*,
  *AML to CML Converter*, *Converter Button*) instead of one long list.

# v1.0.0

* Ported **PauseStats** by XJotaBeLikeX to Geometry Dash 2.2091 / Geode 6.1.0.
* **Menu Music** is now a real volume slider in the main menu settings instead of the vanilla
  checkbox (the checkbox is gone), and its volume is stored separately, so it no longer follows
  the Music slider.
* Inline percentage fields for **Music** and **SFX** (main menu settings and pause menu) and for
  **Menu Music**: click the field and type an exact value from 0 to 100 with two decimals
  (`80.00`, `2.35`, `99,9`). No popup - the field is always there.
* The fields follow the sliders for the whole drag (live dragging is turned on for the vanilla
  sliders and the values are polled every frame as well), and the sliders follow the fields.
* **AML to CML converter** ported from the standalone AML to CML mod: an **AML to CML** button in
  the pause menu opens the converter, plus optional auto-convert on start. The button position
  and size are configurable.
* Fixed level songs starting at 100% instead of the Music volume after the menu music was
  changed.
* Less work in hot paths: the audio engine hook no longer reads mod settings every frame, and
  the object / checkpoint counts are computed once per level instead of on every pause.
