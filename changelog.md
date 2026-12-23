# v1.0.0

* Ported **PauseStats** by XJotaBeLikeX to Geometry Dash 2.2091 / Geode 6.1.0.
* **Menu Music** is now a real volume slider in the main menu settings instead of the vanilla
  checkbox (the checkbox is gone), and its volume is stored separately, so it no longer follows
  the Music slider.
* Inline percentage fields for **Music** and **SFX** (main menu settings and pause menu) and for
  **Menu Music**: click the field and type an exact value from 0 to 100, decimals allowed
  (`80`, `2.3`, `99,9`). No popup - the field is always there.
* The fields follow the sliders (and the sliders follow the fields) in both menus.
* Fixed level songs starting at 100% instead of the Music volume after the menu music was
  changed.
