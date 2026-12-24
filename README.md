# Sensus Capture

Sensus Capture backs up an IHU-3.0 to the installed app's data folder and exports
the result to a USB drive. It runs in the regular maximized Sensus tile
on Windows CE 7 ARM. Keep the unit powered during capture and leave the
drive connected until the app reports **Copy finished**.

## Using the app

| Button | Operation |
| --- | --- |
| **Capture** | Checks the reader and space, removes the previous local set, then reads NOR and the eMMC user area. Press **Cancel** to stop. |
| **Copy** | Copies a complete set to a new `capture-YYYYMMDD-HHMMSS` folder at the USB root and reads it back to verify every file. A numeric suffix avoids collisions if the unit clock repeats. |
| **Delete** | Removes the app's local set, including partial files. Exported USB folders are independent. |

Copy is disabled while busy or without a mounted USB drive. If several
drives are present, the app selects the first `UH<number>` mount in name
order. Delete is disabled while busy or when there are no capture files.
The status and progress bar appear below the buttons. Acquisition and copy
run in a separate process so the UI stays responsive.

The app keeps one local set in `data\capture` under its installed package.
For package `0x00000081` the path is `\HDD3\Qt\0x00000081\data\capture`.
The UI and worker derive this location from their executable directory.
The files are removed when the whole package, including `data`, is removed.
The Sensus uninstall process has not been tested for this package.
Export anything you want to keep before replacing a capture or removing
the app. Delete only clears `data\capture` and refuses unexpected files
or nested directories. The app leaves settings and USB exports alone.

On other units upgraded from the earlier build, move any existing
`\HDD2\SensusCapture` set into the package's empty `data\capture` directory
before the first capture. The new build only reads the package location.
Keep the original until the transferred files are verified.
If a run stops, files ending in `.partial` may remain. Start Capture again
or use Delete. A USB folder without its final `capture.txt` is incomplete.
Copy never overwrites an existing USB folder.

## What is captured

Allow at least 7 GiB free on the app's volume and on USB. The source readers from
`sensus-dump` are read-only. This is a live image, so mounted files may
change during the read. Keep these backups private.

| Output | Contents |
| --- | --- |
| `nor-full.bin` | All 8,388,608 bytes of NOR, checked by a second read |
| `emmc-000.bin` through `emmc-025.bin` | All 13,533,184 sectors of the eMMC user area, including hidden sectors. The first 25 parts are 256 MiB each and the last part is 208 MiB. |
| `emmc.txt` | Original extent and CRC32 map for the 6,928,990,208-byte eMMC image |
| `capture.txt` | Revision, CRC32 and size for every completed file above |

The IHU-3.0 reader excludes separate hardware boot partitions and RPMB.
The split format fits volumes with a 4 GiB per-file limit. To independently
check the eMMC data on a PC, pass the exported directory to the sibling
project's verifier. Replace the sample folder with the actual USB path.

```powershell
py ..\sensus-dump\ihu-3.0\emmc-dump\restore.py 'E:\capture-20110101-123456'
```

## Build requirements

- Windows, Python 3 with the `py` launcher, and Visual Studio 2008 C++ tools.
  The build uses the `VS90COMNTOOLS` environment variable set by Visual Studio.
- Toradex CE700 SDK with ARMv4i support and Qt 5.1 for Windows CE ARM.
- A `sensus-sdk` checkout containing `sdk\spa\sensus_spa.pri`.
- A `sensus-dump` checkout containing `build.py` and the `ihu-3.0`
  reader sources. It defaults to a sibling directory, `..\sensus-dump`.

The worker build looks for Visual Studio and the CE SDK in their standard
installation paths. Set `VS2008_ROOT` and `CE_SDK_ROOT` if they are elsewhere.
Qt's `qmake.exe` defaults to
`C:\Qt5.1\qt-toradex-ce7-arm-5.1.0\bin\qmake.exe`. Set `QMAKE` to
override it. Both dependency checkouts remain separate from this project.

## Build

Set `SENSUS_SDK` to the SDK directory. From the project root in PowerShell,
with `sensus-sdk` next to this checkout, run:

```powershell
[Environment]::SetEnvironmentVariable('SENSUS_SDK', (Resolve-Path '..\sensus-sdk\sdk').Path, 'User')
$env:SENSUS_SDK = [Environment]::GetEnvironmentVariable('SENSUS_SDK', 'User')
```

If `sensus-dump` is elsewhere, set `$env:SENSUS_DUMP` to its checkout
directory. Build from the project root:

```powershell
.\build-ce7.cmd
```

The script builds `SensusCapture.exe`, `CaptureWorker.exe`,
`nor-reader.dll` and `emmc-reader.dll` in `app` and stages the device
folder under `build\0x00000081\`. The build makes no changes on the device.

## Device update and testing

The development package ID is `0x00000081`. For an installed development
copy, wait for the worker to finish and open **Driver Performance** so
Sensus closes the view. Update `\HDD3\Qt\0x00000081\app\` from the staged
`app` directory. Keep the existing `data` folder. Reopen **Sensus Capture**
from Applications. If the device has loose QML, keep it in sync with the
executable because loose QML takes priority over embedded resources.

The IHU-3.0 launcher keeps icon copies across reboots. When updating this
development install, check the existing `0x00000081001.png` under each of
`\SD\Qt\APPICON`, `\SD\Qt\OTAICON` and `\SD\Qt\MINIICON`. If they still
match Capture's old icons, back them up and refresh them from `icon.png`,
`otaicon.png` and `miniicon.png`, respectively. Keep the cached filenames.
Reboot to reload the icons and check that the white arrow and tray fit
above both lines of the **Sensus Capture** label in **Applications**.

Press **Home** and check that the fourth tile shows a white arrow and tray
beside **Sensus Capture** on the system tile background.
Tap the tile and check that the maximized view shows
the buttons and status without the tile icon or title. Expand the radio
and press **Home** again. The fourth tile should still show the icon and name.

The [historical VBF installation notes](INSTALLATION.md) describe the
earlier greeting build. The old VBF spec does not include the storage
worker and reader DLLs. Use the complete folder build for this version.

Run the host checks with MinGW-w64 `g++` and Python on PATH. The test
script installs PySide6 Essentials under `build` for offscreen QML tests.
Device builds still use Qt 5.1.

```powershell
pwsh -NoProfile -File .\tests\test-host.ps1
py -B -m unittest discover -s ..\sensus-dump\tests -b
```

## Layout

- `app/` contains the manifest, launcher icon, tile and `qml/main.qml`.
  Save `ManifestFile.ini` as UTF-16LE with a BOM (`FF FE`) for QtArbiter.
- `data/LocalSettings.ini` supplies the initial writable settings.
- `project/SensusCapture.pro` links the shared SDK.
- `project/tile.svg` supplies the white arrow and tray on a transparent
  background. Render the full SVG, including its margins, at 84 × 84 for
  `app/icon.png` and `app/otaicon.png`, 176 × 176 for `app/tile.png`, and
  80 × 80 for `app/miniicon.png`. The two-tone button inside the app uses
  `project/capture.svg` and `project/capture.png`.
- `src/main.cpp` uses the SDK's HMI bridge and maps screen touches into the
  bottom-aligned Qt viewport. The maximized tile retains the surrounding
  Sensus controls.
- `src/MinimizedTile.cpp` sends the icon and name to the Sensus shell when
  minimized and clears them when maximized. The build uses
  `project/TileDescription.def` to link the tile API missing from the SDK's
  import library.
- `src/CaptureController.cpp` handles buttons and USB polling. `Session.h`
  shares operation progress and cancellation with the native worker.
- `src/worker/Ihu30.h` adapts both upstream capture routines, while
  `Ihu30Format.h` checks the expected file layout. Add future acquisition
  backends to the table in `Worker.cpp`. USB export and deletion are shared.
