# Install Slow Slip dev 2

**M-VAVE FM-1 only** · Package `Slow-Slip-dev2.fwsc` · Device ID after installation `FM-1_971000`

Installing replaces the current instrument. Back up anything you care about, including patches and sequences. Have a known working return package for your FM-1. Stop playback, lower monitoring and connect just one FM-1 with a USB data cable. Close other MIDI and firmware tools. Keep USB and power connected throughout both passes and the restart.

[Download the kit](https://github.com/zmichels/fm1-slow-slip/releases/download/dev-2/Slow-Slip-dev2-FM1.zip) and extract it. Open a terminal inside the extracted folder. The kit includes the Python installer from fm1-base. If you already use an FM-1 flasher that takes local Felucca packages, select the extracted `.fwsc` and verify the package ID.

The SHA-256 of the tested firmware is `e3e79c1eb1a77ed07034ab1d5a04c96f79964618fea6f3844bfab52eea5f0981`. Run `shasum -a 256 Slow-Slip-dev2.fwsc` on macOS, `sha256sum Slow-Slip-dev2.fwsc` on Linux or `Get-FileHash Slow-Slip-dev2.fwsc` in PowerShell. Stop if the digest differs.

## Identify the device

Use Python 3.11 or newer. The dependency install requires internet access.

**macOS or Linux**

```sh
python3 -m venv fm1env
./fm1env/bin/python -m pip install mido python-rtmidi
./fm1env/bin/python tools/fm1_install.py --info
```

**Windows PowerShell**

```powershell
py -3 -m venv fm1env
.\fm1env\Scripts\python.exe -m pip install mido python-rtmidi
.\fm1env\Scripts\python.exe tools/fm1_install.py --info
```

Check for the expected running instrument. Stop for an unexpected identity, unknown flash chip or unfinished update. If running M-VAVE Open, follow its instructions for returning to stock first.

## Write and verify

**macOS or Linux**

```sh
./fm1env/bin/python tools/fm1_install.py Slow-Slip-dev2.fwsc --classic --no-resources
```

**Windows PowerShell**

```powershell
.\fm1env\Scripts\python.exe tools/fm1_install.py Slow-Slip-dev2.fwsc --classic --no-resources
```

Check the device again and confirm the package is `FM-1_971000` before entering **y**. Wait for completion and run the identification command again. Slow Slip starts stopped on **Relay** or an existing **USER** recipe. Press PLAY with MASTER low. [Controls](README.md)

## If interrupted

Keep power connected. Let the installer finish or report an error. If this exact update stopped in the loader, restore the USB connection and repeat the same write command with the same package. If the identity is unfamiliar or an error repeats, stop and save the message. Use the [FM-1 recovery guide](https://thefirmwarehub.com/kb/) before trying another write. Reinstalling a previous firmware cannot guarantee recovery of projects.

## Tested on one FM-1

Dev 2 was installed over Slow Slip dev 1 with FM1Kit. It loaded the existing USER recipe. A 20-second stereo USB recording covered Orbit, bypassing Groove, switching among all six sounds and pausing. Sampled audio CPU readings ranged from 20 to 48 percent with zero reported underruns.

The [package check](verification/preflight.txt) identified support for both FM-1 flash chips. The bundled installer passed [simulated transfers](verification/installer.txt) from V15, V16, dev 1 and a waiting loader. Direct installation from stock, writing a USER recipe, rollback and other hardware revisions remain unverified on a physical device. Bluetooth is off. Screen reader support is incomplete.

## Saving

Stop playback and press **SAVE** to replace the single USER recipe. Look for **SAVED USER**. The instrument loads that recipe at startup. On **SAVE BLOCKED** the app has declined to write because it cannot verify the storage area. On **SAVE FAILED** the write did not complete successfully. Do not assume the latest changes were saved.

The [simulator checks](source/tests/flash_guard.py) use synthetic storage to exercise the two settings sectors at `0xB7000` and `0xB8000`. Other firmware can use these same addresses. Keep backups when changing instruments.
