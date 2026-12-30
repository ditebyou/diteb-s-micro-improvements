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
