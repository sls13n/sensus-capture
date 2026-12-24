# Sensus Capture

Sensus Capture backs up the NOR flash and eMMC user area of a Sensus IHU-3.0
running Windows CE 7 (ARM). It stores one capture locally and can export a
verified copy to USB.

## Download and installation

Download the [latest VBF release](https://github.com/sls13n/sensus-capture/releases/latest).
Under **Assets**, choose `SensusCapture-<version>.vbf` and its matching `.sha256`
file. The VBF contains the complete app package, including the capture worker
and NOR and eMMC reader DLLs.

1. Compare the downloaded VBF's SHA-256 with the value in its `.sha256` file.
2. Copy the VBF to the root of a USB drive recognised by the head unit. Keep
   other VBF packages off that drive so the intended package is selected.
3. Safely eject the drive, reconnect it to the computer and check the copied
   file's SHA-256 again. Then safely eject it for use in the car.
4. With the car parked and the head unit powered, insert the USB drive and
   follow the USB software-update prompts. The confirmation may be labelled
   **Gracenote update**. Select **Yes** once to approve installation.
5. Keep the head unit powered and the USB drive connected until installation
   finishes. Then remove the drive and open **Sensus Capture** in **Applications**.

The head unit skips a VBF if its version is already installed. See the
[package tool's installation and version notes](https://github.com/madboydwg/vbf-usb-pack#how-a-package-is-installed)
for more details.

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

## Credits

Thanks to [madboy (madboydwg)](https://github.com/madboydwg) for
[vbf-usb-pack](https://github.com/madboydwg/vbf-usb-pack), the tool used to build
and inspect the VBF app package, and for documenting the package format and
installation process.

## License and support

Sensus Capture is licensed under the [MIT License](LICENSE).

This project is self-supported. You are responsible for installation,
troubleshooting and recovery. No support or maintenance is guaranteed.

Use the software at your own risk. It is provided "as is", without any warranty.
The authors and copyright holders accept no liability for damage, data loss or
other claims arising from its use, as set out in the [license terms](LICENSE).
