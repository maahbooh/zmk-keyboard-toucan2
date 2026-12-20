# ZMK config for beekeeb Toucan2 Keyboard

[The beekeeb Toucan2 Keyboard](https://beekeeb.com/introducing-toucan2/) is a wireless split 42-key column‑stagger keyboard that a display and a trackpad, with an aggressive stagger on the pinky columns.

# Customizations

- **Keymap**: [config/toucan.keymap](config/toucan.keymap)
- **General configs**: [boards/shields/toucan/toucan_left.conf](boards/shields/toucan/toucan_left.conf) and [boards/shields/toucan/toucan_right.conf](boards/shields/toucan/toucan_right.conf)
- **Swipe shortcuts**: the `swipe_button_mapper` node in [boards/shields/toucan/toucan.dtsi](boards/shields/toucan/toucan.dtsi)
- **Invert scroll / trackpad settings**: the `tps43_trackpad` node in [boards/shields/toucan/toucan_right.overlay](boards/shields/toucan/toucan_right.overlay)

# License

The code in this repo is available under the MIT license.

The included shield nice_view_gem is modified from https://github.com/M165437/nice-view-gem licensed under the MIT License.

The linked trackpad module is based on https://github.com/geeksville/zmk_driver_azoteq

ZMK code snippets are taken from the ZMK documentation under the MIT license.

The embedded font QuinqueFive is designed by GGBotNet, licensed under under the SIL Open Font License, Version 1.1.

## Changes on this fork (branch `touchpad-gpd-like`)

Goal: make the trackpad behave like the GPD Pocket 4 built-in touchpad (Kubuntu / libinput).

- Vertical two-finger scroll direction flipped (`invert-scroll-y` commented out in `toucan_right.overlay`).
- Double-tap-and-hold drag (libinput "tap-and-drag"), via `zmk,input-processor-tap-drag`
  ported from [colincreasman/toucan2](https://github.com/colincreasman/toucan2) (MIT).
  Tune it on the `tap_drag` node in `toucan_right.overlay`.
- Only the right half needs flashing. Do not flash the left half or `settings_reset`
  (the keymap edited in ZMK Studio lives on the left half).
