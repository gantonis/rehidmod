# rehidmod: rehid with a fake gyroscope

> **This is a fork of [rehid](https://github.com/hax0kartik/rehid) by [hax0kartik](https://github.com/hax0kartik).**
> All of rehid, its HID module rewrite, the remapping system and rehidhelper, is hax0kartik's work.
> This fork changes **one file** (`source/Gyroscope.cpp`) for consoles with a broken gyroscope.
> Please don't report issues with this fork to the original rehid project.

## Who this is for

3DS consoles whose **gyroscope chip is dead**. Typical signs:

- Holding **Y+B** on the HOME Menu opens Motion Sensor Calibration, and tapping **Calibrate** freezes the console.
- Gyro games hang on a black screen at boot or when motion controls start, e.g. *The Legend of Zelda: Majora's Mask 3D* or *Face Raiders*.

If calibration completes normally on your console, you don't need this fork.

## What it changes

The HID system module only writes gyro samples, and wakes up the games waiting for them, when the gyro chip raises its "data ready" interrupt. A dead chip never raises it, so anything that waits for gyro data waits forever.

In this fork:

- The gyro chip is **never accessed** over I2C.
- A **100 Hz timer** replaces the chip's interrupt.
- Every sample is the console's own **calibrated zero point**, so games see a working gyro that is perfectly still.

As a result:

- Gyro games boot and play normally.
- Motion aiming that relies on the gyro (turning left/right) does nothing. Tilt that games read from the **accelerometer** (a separate sensor) still works.
- Everything else is unchanged rehid, including button remapping.

**Don't use this on a console with a working gyroscope.** You would lose gyro controls for nothing.

## Install

Requires [Luma3DS](https://github.com/LumaTeam/Luma3DS) (tested on v13.5).

1. Download `0004013000001D02.cxi` from [Releases](../../releases).
2. If `/luma/sysmodules/0004013000001D02.cxi` already exists on your SD card, rename it to `0004013000001D02.cxi.bak`.
3. Copy the downloaded file to `/luma/sysmodules/`.
4. Hold **Select** while powering on to open the Luma configuration, and enable **Enable loading external FIRMs and modules**. Press **Start** to save.
5. Power the console **off and on**. A sleep or soft reset is not enough.

You **don't** need to install stock rehid first. This file is the complete module.

If you use rehidhelper for button remapping, **never press "Download Rehid"**: it replaces this file with stock rehid, and the freeze comes back.

## Uninstall

Either:

- turn off **Enable loading external FIRMs and modules** in the Luma configuration, or
- delete `/luma/sysmodules/0004013000001D02.cxi` (or restore your `.bak`).

## Button remapping

Works exactly as in rehid. See the [original rehid README](https://github.com/hax0kartik/rehid#readme) for how to write `rehid.json` and per-title remaps.

## Building

GitHub Actions builds this fork on every push to `master`; the `.cxi` is under the run's **Artifacts**.

To build locally, install devkitPro (3DS development) and makerom, then run `make` from the devkitPro MSYS2 shell.

## Credits

- **[hax0kartik](https://github.com/hax0kartik)**: rehid, which is everything in this repository apart from the gyroscope change.
- The rehid credits: luigoalma (help and testing), Druivensap (testing), and the Luma3DS developers and contributors.
- **[gantonis](https://github.com/gantonis)**: the fake-gyroscope change in `source/Gyroscope.cpp`.

Use at your own risk.
