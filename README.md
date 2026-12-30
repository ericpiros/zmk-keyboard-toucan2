# ZMK config for beekeeb Toucan2 Keyboard

[The beekeeb Toucan2 Keyboard](https://beekeeb.com/introducing-toucan2/) is a wireless split 42-key column‑stagger keyboard that a display and a trackpad, with an aggressive stagger on the pinky columns.

# USB dongle

The build includes an optional XIAO BLE USB dongle central. Flash the firmware
artifact named `toucan_dongle` to the dongle, `toucan_left_dongle` to the left
half, and the regular `toucan_right` artifact to the right half. The regular
`toucan_left` artifact remains available for using the keyboard without a dongle.

Before first pairing, flash `settings_reset` to the dongle and both halves, then
flash their normal firmware. The dongle must be connected to the host for the
keyboard to work in dongle mode.

The left-half Nice!View remains active in dongle mode. Its layer, output/profile,
WPM, and both half-battery indicators are synchronized from the dongle/other half.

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
