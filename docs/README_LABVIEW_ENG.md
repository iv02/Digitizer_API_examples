# Digitizer API for LabVIEW

The front panel of `Acquire.vi` exposes device discovery, firmware settings, configuration files, network recovery, acquisition and event monitoring. The VI calls the same `DigitizerInteractor` as the C++ example through the Windows SDK. The steps below can also be used to build another VI around the same SDK.

[Русская версия](README_LABVIEW_RU.md) · [Acquire.vi](../labview/Acquire.vi) · [DLL and VI reference](../digitizer-api/win64/Release/labview/README.md)

## Dependencies and project setup

Use LabVIEW 2026 Q3 x64 on Windows with `digitizer-api/win64/Release/labview`. The directory contains the VI library, the DLL, and its runtime dependencies. Start a fresh LabVIEW process from PowerShell so it inherits the SDK path. Run these commands from the repository or package root.

```powershell
$lv = (Resolve-Path '.\digitizer-api\win64\Release\labview').Path
$env:PATH = "$lv;$env:PATH"
& "$env:ProgramFiles\National Instruments\LabVIEW 2026\LabVIEW.exe" (Resolve-Path '.\labview\Acquire.vi').Path
```

Keep the relative positions of `labview` and `digitizer-api`. Press the Run arrow once. `State` moves to `Discover`. Use `Exit` to close the session. If the arrow is broken, open the Error List and check which `digitizer-labview.lvlib` and DLL LabVIEW resolved. A different library version can have the same VI names and different connectors.

### Assemble the portable example

The LabVIEW packaging target requires Windows and CMake 3.23 or later. It uses prebuilt VIs and copies the SDK and both guides into `out/build/labview/package`. To supply another matching SDK, set `DIGITIZER_LABVIEW_ROOT` to the directory containing the `.lvlib` and DLL.

```powershell
cmake -S . -B out/build/labview -DDIGITIZER_API_EXAMPLES_BUILD_LABVIEW=ON
cmake --build out/build/labview --config Release --target labview-example
```

### Where to find the C++ example actions

| C++ example | LabVIEW front panel |
| --- | --- |
| Select a device from the table | Select a row in `Discovered devices` and run `Use selected device`. |
| Connect / Disconnect, Start / Stop | Use the four actions ending in `selected device`, or use the guided `Configure` / `Measure` cycle. |
| Show diagnostics, change or reset network settings | Use the corresponding command in `Action`. For reset, also set the target ID and confirmation. |
| Download settings / Show FW Settings | `Download settings` and `Show firmware JSON`. |
| Refresh sections / Get Settings List | `Refresh firmware list` and select an entry in `Firmware`. |
| Get / Set / Upload settings | `Read`, `Set local value (JSON)`, then `Upload settings`. |
| Check / download / upload configuration | `Check .dconf`, `Export .dconf`, `Apply .dconf`. |
| User telemetry / Clear log | `Enable user telemetry`, `Disable user telemetry`, `Clear log`. |
| Event table and waveform/spectrum plot | `Event fields`, `Waveform`, `Spectrum`, plus the received JSON. |

## Architecture

```mermaid
flowchart LR
    Panel[Acquire.vi] --> VIs[digitizer-labview.lvlib]
    VIs --> DLL[digitizer-labview.dll]
    DLL --> API[DigitizerInteractor]
    API <--> Device[Digitizer]
    API --> Queue[Event queue]
    Queue --> Panel
```

One U64 handle owns one session per process. Keep calls sequential on the LabVIEW UI thread when using the DLL directly. The supplied wrapper VIs set the calling convention and manage the UTF-8 result buffer. Use the status output (`function return`) alongside the LabVIEW error cluster. A nonzero DLL status has a separate meaning from a LabVIEW wiring or execution error.

## Core workflow

```mermaid
flowchart TD
    Create[Create] --> Discover[Discover]
    Discover --> Connect[Connect]
    Connect --> Download[Download settings]
    Download --> Edit[Read or edit]
    Edit --> Upload[Upload and read back]
    Download --> Start[Start measurement]
    Start --> Poll[Poll events]
    Poll --> Stop[Stop measurement]
    Stop --> Disconnect[Disconnect]
    Upload --> Disconnect
    Disconnect --> Destroy[Destroy]
```

## 1. Device discovery

The SDK listens for device announcements on UDP port 27480. `Devices (JSON)` shows a snapshot. Allow up to 20 seconds for discovery. Each item contains an `id` string and a `values` array in header order. `Device ID` is the decimal target. `Active device ID` identifies the device used by the current configuration or acquisition cycle.

Select a row in `Discovered devices`, choose `Use selected device` and press `Run action` to copy its ID to `Device ID`. `Refresh devices` reads a new snapshot on demand. The five columns are name, ID, state, serial number and description. You can also enter an ID directly.

| SDK VI | Result |
| --- | --- |
| `digitizer create.vi` | Returns the U64 session handle. A second session returns status 7. |
| `digitizer get device headers json.vi` | Display headers for name, ID, state, serial number and description. |
| `digitizer get devices json.vi` | Current rows. Use the ID, independent of row order. |
| `digitizer get device channels.vi` | U16 hardware channel count for a known ID. An unknown ID gives zero. |

### Using the discovery result in your own diagram

Wire `handle` from `digitizer create.vi` to `digitizer get devices json.vi`. Read `UTF-8 result` after success. For the example below, the next call is `digitizer connect.vi` with that same handle and I64 `device_id = 123456789`. Re-read the snapshot after a discovery event if the list was initially empty.

```json
[{"id":"123456789","values":["d125-x16-emu","123456789","Disconnected","57920","Standalone digitizer emulator"]}]
```

## 2. Connection, diagnostics and IPv4

Enable `Configure` for the selected device. The VI connects, downloads the settings, reads the channel count and populates the lists. `State = Settings` means the editor is ready. Turn `Configure` off to disconnect. In your own diagram, use `digitizer connect.vi`, `digitizer is connected.vi` and `digitizer disconnect.vi`. Stop an active measurement before disconnecting.

The four actions `Connect selected device`, `Disconnect selected device`, `Start selected device` and `Stop selected device` operate on `Device ID`. Use them to manage another discovered device independently of the `Configure` and `Measure` switches. The switches continue to control their own active device. Data from both command paths reaches the same event display.

For panel commands, select `Action` and press `Run action` once. `Action status` is the DLL call status. `Action result` displays the last textual result. The commands run in the discovery, settings or polling state. For a device operation the active cycle uses its active ID. The emergency reset uses the explicitly entered `Device ID`.

| Action | Inputs and result |
| --- | --- |
| `Show diagnostics` | `digitizer get device diagnostics json.vi` returns `device_id`, `connection`, `error_code`, `error_text`. |
| `Change IPv4` | On a connected device, enter `IPv4 address`, `Gateway`, `Subnet mask` in dotted-decimal form. `digitizer set device ip.vi` returns the call result. Gateway and mask are supported from protocol 1.8.1. |
| `Reset network by ID` | Enter a decimal ID in the U32 range and enable `Confirm network reset`. `digitizer reset device network settings.vi` queues the targeted broadcast to port 27552. It works before discovery. Status 0 confirms dispatch. The protocol sends no acknowledgement. |

`Unknown` means the device is unknown or removed. `Disconnected` is a known offline device, `Connected` a working connection, `Unstable` a temporary communication failure and `Lost` an unexpected loss of connection. Read a snapshot for the initial state. Subsequent diagnostic changes appear in `Event log`.

### Interpreting a diagnostics snapshot

```json
{"connection":"Unknown","device_id":"123456789","error_code":0,"error_text":""}
```

This is a valid snapshot for an ID currently unknown to the manager. The call itself can return 0. To diagnose a known device, inspect all three fields together. For an IPv4 change the SDK requires distinct usable host addresses for device and gateway in the same subnet, with a contiguous prefix from /1 to /30. For example, the emulator accepts device address `192.0.2.20`, gateway `192.0.2.1`, mask `255.255.255.0`.

## 3. Events, telemetry and measurement data

`Acquire.vi` enables single events, batches, discovery and diagnostics at startup (mask 15). `Enable user telemetry` adds bit 16. `Disable user telemetry` removes it. In both modes batches are split into individual records for the display. `Command history` records the actions run from the menu. `Clear log` clears both histories. Discovery, diagnostic changes, user telemetry and measurement start records are logged. For `MeasurementStart` the device ID and RTC are decimal strings.

| Bit | `kind` from `digitizer poll event json.vi` | Contents |
| --- | --- | --- |
| 1 | `data` | Single measurement event. |
| 2 | `data` or `data_batch` | With `preserve_batches = 1`, `events` preserves the ordered batch. |
| 4 | `device_discovered` | Decimal `device_id`. |
| 8 | `device_diagnostics` | Current connection state and error fields. |
| 16 | `telemetry` | Device ID and the decoded `user` array. |

In another VI, wire the handle, `mask = 31` and `preserve_batches = 1` to `digitizer set event subscriptions.vi` for all notifications with original batch boundaries. Poll with a short timeout. Status 6 means the queue was empty. The queue holds 1024 entries. Read `pending` and `dropped` with `digitizer get queue stats.vi` when accounting for acquisition loss. Mask 0 unsubscribes from future events. Entries already queued remain readable.

### Packet fields and plots

`Latest event (JSON)` shows the received record. [Decode event.vi](../labview/Decode%20event.vi) decodes records for all panel modes. `Waveform` plots `waveform.samples` by sample index. `Spectrum` plots `info.spectrum` by bin. Either payload can be absent. `Event fields` shows the latest PSD or PHA information as field/value pairs. It keeps the device ID and RTC as text. The queue is shared by devices; associate records with their embedded ID.

| Packet codes | Payload |
| --- | --- |
| 0, 2, 4, 7 | Interleaved, PSD, PHA and split waveforms. The record includes sample count through the array length and `decimation_factor`. |
| 1, 3 | PSD and PHA. Both include `device_id`, `channel_id`, `rtc`, `event_counter`. PSD adds short/long charges, CFD values, baseline, height, PSD counter/value. PHA adds trap baseline and heights and two RC-CR2 samples. |
| 5, 6 | Device-specific Detectron 2D/statistics data. |
| 8, 9 | `DeviceSpectrum16` and `DeviceSpectrum32`. Read `spectrum` and `spectrum_type`. |
| 10, 11, 12 | PSD v2 and reduced PSD/PHA information. |
| 13, 14, 255 | Telemetry, measurement start and invalid packet respectively. |

### Using the decoder independently

Wire the string from `digitizer poll event json.vi` to `Event JSON` of `Decode event.vi` when the poll returns status 0. Use the following outputs on the consumer diagram.

| Output | How to use it |
| --- | --- |
| `Kind` | Dispatch on the outer JSON `kind`. Telemetry and diagnostic events keep their own payloads. |
| `Packet type` | For a data event, identifies the information packet. Code 14 selects the measurement-start record. |
| `Fields` | A two-column string array for PSD (1) and PHA (3). It can be wired directly to a LabVIEW table. |
| `Waveform`, `Spectrum` | One-dimensional numeric arrays. Update the corresponding plot only when its array is nonempty. |

For a record containing only a start marker, both plot arrays are empty. The preceding waveform and spectrum remain visible on the example panel. Read the marker's `info.rtc` as a string if it must be exported with full precision.

## 4. Settings transfer

`Download settings` requests the schema and device values with `digitizer download settings.vi`. `Show firmware JSON` uses `digitizer get firmware settings json.vi` to show the cached `schema` and `values` strings. The device snapshot and the editable local model serve different purposes. Downloading again reloads values from the instrument, so finish pending edits first.

### Configuration files (`.dconf`)

Enter the full path in `Configuration file`. Select one of the following actions and press `Run action`.

| Action | SDK sequence | How to interpret the result |
| --- | --- | --- |
| `Check .dconf` | `digitizer read configuration file.vi` → `digitizer get configuration result json.vi` | Checks opening and decoding independently of any device. |
| `Export .dconf` | `digitizer download settings.vi` → `digitizer write configuration file.vi` | Exports fresh device settings and schema. Check `Action status` and use a writable destination. |
| `Apply .dconf` | `digitizer download settings.vi` → `digitizer apply configuration file.vi` → `digitizer get configuration result json.vi` | On a connected device with initialized models, checks the file and active schema, then submits the configuration. Download and verify the values afterwards. |

Read and apply have two results. `Action status = 0` means the DLL returned a configuration result. Inspect both `status` and `message` in `Action result`. For example, an unavailable file can produce `Action status = 0` and `{"status":0,"message":"Unable to open configuration file"}`.

| `status` | Meaning |
| --- | --- |
| 0 | File open error. |
| 1 | Invalid file format. |
| 2 | Device schema or models unavailable. |
| 3 | Settings incompatible with schema or models. |
| 4 | Device not ready. |
| 5 | File read successfully, or configuration validated and submitted, depending on the operation. |

## 5. Firmware sections and parameters

After the settings load, select `Firmware` and then `Parameter`. The section list comes from `digitizer get fw type names json.vi` and includes custom sections as well as `Device`, `PHA`, `PSD`, `WAVEFORM` and `Spectrum` when present. The parameter list comes from `digitizer get setting names json.vi`. Use `Refresh firmware list` in the settings editor to reload the sections and their parameter list. Preserve spelling and case. `Listed firmware` identifies the section used to build the parameter list.

For numeric callers, `digitizer get fw types json.vi` returns `{value,name}` entries for known enum values. `digitizer fw type to name.vi` and `digitizer fw name to type.vi` perform the conversions. `Spectrum` is value 4. For a custom section, pass its string name directly.

| Section | Column | Use |
| --- | --- | --- |
| `Device` | 1 | Device-wide value. |
| Channel section | 0 | General/default value. Writing may update multiple channels according to the model. |
| Channel section | 1 through `Channels` | Individual channel, numbered from 1 in the settings API. |

**Read one parameter.** Set `Channel` and press `Read`. `Last read parameter` identifies the section, parameter and column. `Last read value` shows the result. In your own VI use `digitizer get setting json.vi`; its result has the form `{"value":…}`.

**Edit several parameters and send them together.** For each parameter enter a valid JSON scalar in `New value (JSON scalar)` and run `Set local value (JSON)`. Use `true` for a Boolean, `250` for a number, or `"text"` for a string. Each successful `digitizer set setting json.vi` updates the local model. Run `Upload settings` once when finished. The VI calls `digitizer upload settings.vi`, then downloads the settings again after success. An error can leave earlier sections applied. Read back the affected settings.

**Quick edit.** The original `New value` / `Apply` controls send an individual edit immediately. `Setting status` reports the result of this path. Use the staged action above when controlling the exact type of a JSON scalar or collecting multiple changes.

### 64-bit hexadecimal registers

For a schema field with `ui-type: hex-lineedit`, select its section, parameter and column. Run `Read hexadecimal register` for the `0x` representation in `Action result`. For writing, enter the exact decimal JSON integer `18446744073709551615` or the quoted JSON string `"0xFFFFFFFFFFFFFFFF"` and use `Set local value (JSON)` → `Upload settings` → `Read hexadecimal register`. Use a value permitted by the register's schema. Unquoted `0x…` is not valid JSON. Keeping the input as text avoids rounding through DBL.

## 6. Measurement control and complete example

1. Run `Acquire.vi`. Wait for discovery and enter the decimal device ID.
2. Turn on `Configure`. Wait for `Settings`, select a firmware section and a channel, then read a parameter.
3. To save the starting configuration, set `Configuration file` and run `Export .dconf`. Confirm `Action status = 0`.
4. If needed, stage and upload changes, then verify the values. Enable user telemetry to include it in the log.
5. Turn on `Measure`. Observe `Waveform`, `Spectrum`, `Event fields` and the RTC of the start marker. Each display updates when the device sends the corresponding packet type.
6. Turn off `Measure` to stop. Turn off `Configure` to disconnect. Use `Exit` for orderly cleanup.

For a custom acquisition VI, connect `digitizer start measure.vi` → event polling loop → `digitizer stop measure.vi`. Use `digitizer is measuring.vi` for a snapshot. Finish with `digitizer disconnect.vi` → `digitizer destroy.vi`, including the error path. Destroy releases the handle even if a device reports a cleanup failure. With the project emulator, enable `channelEnable`, PHA `outputDataMode=2` and `enableSpectrum` for the chosen channel to exercise both plots.

### Checking the full acquisition path

A device that sends PHA event information and waveform data should update the `Type`, `Device ID`, `Channel` and `RTC` rows, along with its trapezoid fields. An independent spectrum packet updates only the spectrum plot. If discovery succeeds but a plot remains empty, inspect the returned packet type, the channel's `channelEnable` / `outputDataMode`, and spectrum configuration before changing the connection settings.

### Status codes

| DLL status | Meaning |
| --- | --- |
| 0 | Success. For `.dconf` read and apply, also check the configuration status. |
| 1 | Invalid input, session handle or calling thread. |
| 2 | Output buffer too small. The supplied string-result VIs handle resizing. |
| 3 | Requested value unavailable. |
| 4 | Device operation failed. |
| 5 | Invalid value or firmware type. |
| 6 | Event poll timeout. |
| 7 | Another session is active. |
| 100 | DLL caught an exception. |

For a failed call in a custom diagram, read `digitizer get last error.vi` before making another SDK call. For an acquisition error on the example panel, record `State`, `Failed operation` and `Error code`. The repository's C++ guide (`docs/README_ENG.md`) describes the underlying interactor and device protocol in more detail.
