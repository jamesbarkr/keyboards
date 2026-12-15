# keyboards

These are the custom firmware setups for my keyboards; currently, my daily driver is a handwired Skeletyl, with a 5x3 Kyria as a backup. The setups are customized to suit my preferences re: programming language, common shortcuts, and operating systems. They can swap between Colemak and QWERTY, and are fully functional for anything you'd want to do with an ordinary keyboard.


## Building

The repo is a [QMK External Userspace](https://docs.qmk.fm/newbs_external_userspace). The Dilemma v4 trackball only exists in Bastard KB's QMK fork, so build against that rather than upstream QMK:

```sh
python3 -m venv ~/.qmk-venv && ~/.qmk-venv/bin/pip install qmk
brew install osx-cross/arm/arm-none-eabi-gcc@8
export PATH="$HOME/.qmk-venv/bin:/opt/homebrew/opt/arm-none-eabi-gcc@8/bin:/opt/homebrew/opt/arm-none-eabi-binutils/bin:$PATH"
git clone --recurse-submodules -b main https://github.com/Bastardkb/bastardkb-qmk.git ~/qmk_firmware
qmk config user.qmk_home="$HOME/qmk_firmware" user.overlay_dir="$(pwd)"
qmk compile -kb bastardkb/dilemma/3x5_3_trackball -km jamesbarkr
```

`brew install qmk/qmk/qmk` is the usual way to get the `qmk` command, but its formula was broken against current Homebrew Python when this was written, hence the venv.

To flash, put the half that is plugged in into its bootloader: hold Tab and press the top-right key, or hold that half's top corner key (top-left on the left half, top-right on the right) while plugging in USB. Drag the `.uf2` onto the `RPI-RP2` drive, then repeat for the other half.

The `dactyl`, `kyria` and `skeletyl` folders predate this layout and have not been ported to it.
