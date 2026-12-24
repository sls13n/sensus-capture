# Sensus Capture installation check

The device detected build `SC` and displayed the Gracenote confirmation prompt.
The installer had already ended the attempt by the time the user approved it.
Build `SD` corrected a duplicate app part number. On the retry, the unit wrote
all six files under `\HDD3\_Qt\`. Sensus Capture did not appear in Applications.

## SC status messages

| Evidence | Observation | Interpretation |
| --- | --- | --- |
| UART, second boot | The USB installer found one VBF, named Capture, read its module information and started checking installation permissions. | USB detection and initial parsing succeeded. |
| UART and DTS diagnostic line 8611 | The reply handler expected state 1 and reported state 2. Cleanup logged `INSTALL_STATUS_NONE` and `EndUSBInstall()`. | An install reply arrived when DTS was already waiting for confirmation. Cleanup returned it to idle. |
| UART and DTS diagnostic line 5666 | DTS logged the Yes action and reported state 0. The Yes handler expects state 2. | The prompt was stale. Pressing Yes could no longer continue this attempt. |
| Device filesystem and Applications screen | The package directory, manifest, launcher icon and app tile were absent after confirmation. | No completed installation was observed. |

The first error occurred before the Yes action. A late or repeated permission
reply could explain the sequence. The available trace does not identify why
the handler ran after DTS had advanced to state 2. It contains no evidence that the manifest,
destination or a CRC caused either status message.

The local copy of `DTS.exe` and the device copy had the same SHA-256,
`15c06e9f0a1e8eb11fe267fe910f65de347158e7e02df030f2460a9aa59c9a4d`.
Read-only inspection of the two log sites and the cleanup handler established
the expected states. The order of events comes from the live UART observation.

## Package comparison

| Check | SC | SD |
| --- | --- | --- |
| App package ID | `0x00000081` | Unchanged |
| Manifest part number | `00000000AA`, also used by CarPlay Fullscreen on this unit | `00000081AA`, a development identifier |
| VBF version | `SC` | `SD` |
| Size | 204,857 bytes | 204,857 bytes |
| VBF body CRC-32 | `2768E765` | `5AA56D25` |

The SC file read back from USB matched its local SHA-256. Both VBFs passed
the packer's inspection and independent checks of the block CRCs, file
offsets, lengths, file count, manifest encoding and icon dimensions. Each
contains the manifest first, the executable with embedded QML and four PNGs.
The executable and PNGs are byte-identical across builds.

The [format reference](https://github.com/madboydwg/vbf-usb-pack/blob/main/docs/FORMAT.md)
distinguishes the app's OTA part number from the container version and
describes manifest registration after delivery. Both builds use the direct
app directory. The packer resolves it to the intended package folder. The
device used a different path for SD.

## SD retry

The USB drive held only `SensusCapture-SD.vbf` during the reboot. Its SHA-256
matched the local build. After both automatic boots, the UI agent selected
**Yes** once and the screen displayed “Gracenote® data is installing.”

DTS reported success for all six modules, then `PartNumber Write Success`
and `EndUSBInstall()`. The previous SC failure sequence did not recur.
The trace does not establish what resolved the earlier permission issue.

| Check after the installation banner cleared | Result |
| --- | --- |
| `\HDD3\_Qt\0x00000081\app\` | All six files matched the local build by SHA-256. |
| `\HDD3\Qt\0x00000081\app\` | The destination declared in the VBF was absent. |
| `\SD\Qt\APPICON\0x00000081*` | No matching launcher icon. |
| Applications grid | No Sensus Capture tile, including among dimmed entries. |

## Restart with SD already present

The direct destination used in SC and SD differs from the example in
section 3.3 of the format reference. The packer's resolved path alone
cannot establish where the device writes the files. The alternate form
was not tested.

The head unit restarted with the same SD package on USB. DTS listed the
six files, logged `install version match error`, returned to
`INSTALL_STATUS_NONE` and called `EndUSBInstall()`. This matches the
[same-version rule](https://github.com/madboydwg/vbf-usb-pack#the-version-rule-read-this).
No new installation prompt appeared.

After startup, all six files in `\HDD3\_Qt\0x00000081\app\` still matched
the corresponding VBF contents by SHA-256. The expected folder under
`\HDD3\Qt\` and the cached launcher icon were still absent. The UI agent
checked the full Applications grid again and found no Capture tile.
This restart did not complete app registration.
