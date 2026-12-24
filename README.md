# Sensus Capture

Sensus Capture backs up the NOR flash and eMMC user area of a Sensus IHU-3.0
running Windows CE 7 (ARM). It stores one capture locally and can export a
verified copy to USB.

## Usage

Allow 7 GiB of free space on the device and on the USB drive. Keep the unit
powered during capture. Wait for **Copy finished** before unplugging the drive.

- **Capture** replaces the previous backup in the app's `data\capture` folder.
  Press **Cancel** to stop.
- **Copy** exports a complete capture to a new `capture-YYYYMMDD-HHMMSS`
  folder at the USB root and verifies each file.
- **Delete** removes local capture files, including partial captures. USB
  backups are unaffected.

## Build requirements

- Windows with Python 3 (`py` launcher) and Visual Studio 2008 C++ tools
  (`VS90COMNTOOLS` set).
- Toradex CE700 SDK for ARMv4i and Qt 5.1 for Windows CE ARM.
- `sensus-sdk` for the Sensus UI framework.
- `sensus-dump` for the IHU-3.0 storage readers and build tools.

## Build

With both dependencies checked out alongside `sensus-capture`, run these
commands in PowerShell from the project root.

```powershell
$env:SENSUS_SDK = (Resolve-Path ..\sensus-sdk\sdk).Path
$env:SENSUS_DUMP = (Resolve-Path ..\sensus-dump).Path
.\build-ce7.cmd
```

For custom installations, set `QMAKE` to the path of `qmake.exe` and
`VS2008_ROOT` and `CE_SDK_ROOT` to their installation directories.

The device package is in `build\0x00000081\`. It contains the `app` and
`data` folders.

## Tests

With PowerShell 7 and MinGW-w64 `g++` on your PATH, run
`pwsh -NoProfile -File .\tests\test-host.ps1`.
