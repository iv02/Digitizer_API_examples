# Digitizer API: LabVIEW integration

The `digitizer-labview` shared library exposes a C ABI for calling
`digi::DigitizerInteractor` from LabVIEW. It supports device discovery,
connection, firmware settings, configuration files, measurement control and
event polling. Function declarations are in `digitizer_labview.h`.

## Build and installation

Build the full wrapper API with dependencies matching the architecture of
LabVIEW. The LabVIEW library is enabled by default in this build mode.
Existing CMake caches retain their option value; use
`DIGITIZER_API_BUILD_LABVIEW_WRAP=ON` to enable it explicitly.

Run from the root of `Digitizer_API`, using the Qt installation for your system:

```powershell
cmake -S . -B out/build/labview-release -DCMAKE_BUILD_TYPE=Release -DDIGITIZER_API_BUILD_WRAPPER_API=ON -DDIGITIZER_API_BUILD_LABVIEW_WRAP=ON -DCMAKE_PREFIX_PATH=E:/Qt/6.4.3/msvc2019_64
cmake --build out/build/labview-release --config Release --target digitizer-labview
cmake --install out/build/labview-release --config Release
```

The normal SDK installation includes the LabVIEW component. To install only
that component, add `--component LabVIEW` to the install command.

The installed `labview/` directory contains the DLL, import library,
`include/digitizer_labview.h`, and this guide as `README.md`. On Windows it also
contains the runtime DLL dependencies, `digitizer-labview.lvlib`, and its VIs. Distribute the entire directory and add its
absolute path to `PATH` before starting LabVIEW.

Use a Release build for distribution. LabVIEW and all DLLs must have the same
architecture and build configuration. A 32-bit LabVIEW installation requires
an x86 build of the API and its dependencies. The C ABI is portable; runtime
dependency packaging currently targets Windows.

## Generating LabVIEW VIs

On Windows, enable the generation target in the configured wrapper build and
run it with CMake 3.25 or later.

```powershell
cmake -S . -B out/build/labview-release -DDIGITIZER_API_BUILD_LABVIEW_WRAP=ON
cmake --build out/build/labview-release --config Release --target digitizer-labview-vis
```

The target builds the DLL, checks the C declarations against its import library,
and derives a generation plan from the exported API declared in the header.
LabVIEWCLI runs the included `src/labview/Generate Wrappers.vi` with three
arguments: the absolute Windows paths to the generated TSV plan, the staged DLL,
and the output directory. The generator uses the two adjacent VI templates and
helper VIs. Set `DIGITIZER_LABVIEW_EXECUTABLE` to select the LabVIEW installation.

The package is written to `<build>/labview-package/<configuration>/labview/`.
Open `digitizer-labview.lvlib` from that directory. It contains one VI per
export, for example `digitizer get devices json.vi`. String-result VIs resize
their buffers internally and return a LabVIEW string and a status code.
A poll timeout returns status 6 and an empty string.

## Call Library Function Node

Configure every node with **C calling convention (cdecl)**, **Run in UI thread**,
and return type **Signed 32-bit Integer**.

All calls in a session, including creation and destruction, must run
sequentially on the same thread. Calls from another thread return
`DIGITIZER_LV_INVALID_ARGUMENT`. One session is allowed per process because
the interactor callbacks are shared. Use the DLL as the sole owner of the
interactor in that process.

| Parameter | LabVIEW type and passing mode |
| --- | --- |
| `handle` | U64, Value; opaque session token |
| `handle` output from create | U64, Pointer to Value |
| `device_id` | I64, Value |
| `timeout_ms`, `column`, `firmware_type` | I32, Value |
| `buffer_size` | U32, Value |
| `required_size`, `pending` | U32, Pointer to Value |
| `dropped` | U64, Pointer to Value |
| `channels` | U16, Pointer to Value |
| `connected`, `measuring`, `configuration_status` | I32, Pointer to Value |
| Input `const char *` | String, C String Pointer, UTF-8 |
| Output `char *buffer` | Preallocated U8 array, Array Data Pointer |

## Session lifecycle

1. Call `digitizer_create` and retain the U64 handle.
2. Poll `digitizer_get_devices_json` to select a device. Discovery can take
   up to 20 seconds.
3. Call `digitizer_connect` and `digitizer_download_settings`.
4. Read or change settings, then call `digitizer_upload_settings` if needed.
5. Call `digitizer_start_measure` and read events with
   `digitizer_poll_event_json`.
6. Call `digitizer_stop_measure`, `digitizer_disconnect`, and
   `digitizer_destroy`. Clear the stored handle.

Always release the session when an error occurs. Destroy also attempts to
stop and disconnect remaining active devices. If a device rejects cleanup,
destroy returns `DIGITIZER_LV_OPERATION_FAILED` and still releases the session;
the handle is no longer valid.

## Strings and buffers

Strings are UTF-8 and NUL terminated. `required_size` includes the terminating
byte. The caller owns all buffers; the DLL does not return allocated objects.

For a string result:

1. Allocate a U8 array and pass its length as `buffer_size`.
2. If the function returns `DIGITIZER_LV_BUFFER_TOO_SMALL`, resize the array to
   `required_size` and retry.
3. After success, convert the first `required_size - 1` bytes with
   **Byte Array To String**.

A size query is allowed with a null buffer and zero capacity. A null buffer
with nonzero capacity returns `DIGITIZER_LV_INVALID_ARGUMENT`. Device snapshots
can change between calls, so a retry can require another resize.

## Status codes

| Value | Status | Meaning |
| --- | --- | --- |
| 0 | `DIGITIZER_LV_OK` | Call succeeded |
| 1 | `DIGITIZER_LV_INVALID_ARGUMENT` | Invalid argument, handle or calling thread |
| 2 | `DIGITIZER_LV_BUFFER_TOO_SMALL` | Resize the output buffer and retry |
| 3 | `DIGITIZER_LV_NOT_FOUND` | Requested value was not found |
| 4 | `DIGITIZER_LV_OPERATION_FAILED` | The operation failed |
| 5 | `DIGITIZER_LV_INVALID_VALUE` | Invalid setting value or firmware type |
| 6 | `DIGITIZER_LV_TIMEOUT` | No event arrived within the polling timeout |
| 7 | `DIGITIZER_LV_BUSY` | A session already exists |
| 100 | `DIGITIZER_LV_EXCEPTION` | An exception was caught inside the DLL |

After an operation fails, read `digitizer_get_last_error` before making another
API call. Reading the error message or querying its size preserves it.

Configuration file functions return the call status separately from
`configuration_status`. A successful read or apply requires call status 0 and
`DIGITIZER_LV_CONFIG_APPLIED` (5).

## Connection diagnostics and network settings

Call `digitizer_get_device_diagnostics_json` with a device ID to obtain the current snapshot.
The JSON object contains `device_id` as a decimal string, `connection` as
`Unknown`, `Disconnected`, `Connected`, `Unstable` or `Lost`, and the device's
`error_code` and `error_text`. An unknown or removed device returns `Unknown`.

Use `digitizer_set_device_ip` on a connected device with its new IPv4 address,
gateway and subnet mask. `digitizer_reset_device_network_settings` accepts a U32
device ID and forwards the emergency reset request without requiring a connection.
Its success status means the request was queued. The device sends no acknowledgement.

## Firmware settings

After downloading settings, query firmware types with
`digitizer_get_fw_types_json` and parameter names with
`digitizer_get_setting_names_json`. Use `digitizer_get_fw_type_names_json` for the complete
list of section names supplied by the device, including sections without a numeric type.
`Spectrum` is firmware type 4 when present in the schema. The setting VIs accept
section names. Use `digitizer_fw_type_to_name` for callers that have a numeric type.

`digitizer_get_setting_json` returns `{"value": ...}`.
`digitizer_set_setting_json` accepts a JSON scalar: number, Boolean or quoted
string. Changes update the local cache; `digitizer_upload_settings` sends
them to the device. For unsigned 64-bit registers, pass the exact decimal integer
as UTF-8 JSON text. Converting it to a LabVIEW DBL first can lose precision.

Column numbers follow the interactor API: Device current value is column 1,
firmware default is column 0, and individual firmware channels are columns
1 through N. Use `digitizer_get_device_channels` to obtain the channel count.

Use `digitizer_write_configuration_file`,
`digitizer_read_configuration_file` and
`digitizer_apply_configuration_file` for `.dconf` files.

Use `digitizer_get_configuration_result_json` after a read or apply operation to
retrieve its `status` and `message`, including a successful result. Resizing the
buffer and retrying reads the saved result without applying the configuration again.
Before the first read or apply, the function returns `DIGITIZER_LV_NOT_FOUND`.

## Events

`digitizer_poll_event_json` accepts timeouts from 0 to 1000 ms.
Use 0 to 20 ms in a LabVIEW UI loop. A timeout means no event is available.
A size query or an undersized buffer leaves the first event in the queue.

Data events have this structure:

```json
{"kind":"data","info":{},"waveform":{}}
```

Discovery events have this structure:

```json
{"kind":"device_discovered","device_id":"305419896"}
```

Device IDs, RTC values and signed 64-bit PHA fields are decimal strings to
preserve precision. Waveform samples are in `waveform.samples`; spectrum
values are in `info.spectrum`.

Use `digitizer_set_event_subscriptions` to replace the subscription mask for the
session. Combine these flags by bitwise OR.

| Flag value | Interactor callback | JSON kind |
| --- | --- | --- |
| 1 | Single measurement event | `data` |
| 2 | Measurement batch | `data_batch` when `preserve_batches` is 1, otherwise one `data` per entry |
| 4 | Device discovery | `device_discovered` |
| 8 | Device diagnostics change | `device_diagnostics` |
| 16 | User telemetry | `telemetry` |

The default mask is 7 with `preserve_batches` set to 0. For all five callbacks
and original batch boundaries, use mask 31 and set `preserve_batches` to 1.
Mask 0 unsubscribes from future notifications. Already queued entries remain
available. A diagnostics subscription starts at the next change. Read a snapshot
for the current state. Diagnostics events carry the same fields as the snapshot.
Telemetry events carry `device_id` and the interactor's `user` array.
Batch events carry an ordered `events` array of data events from one callback.

The queue holds 1024 events and drops the oldest events on overflow.
`digitizer_get_queue_stats` reports pending and dropped event counts.
Account for dropped events when using this JSON interface for acquisition.

## Portable SDK for Digitizer_API_examples

The `digitizer-api` target builds and installs Debug and Release SDKs,
including the LabVIEW component when `DIGITIZER_API_BUILD_LABVIEW_WRAP=ON`:

```powershell
cmake --build out/build/labview-release --config Release --target digitizer-api
```

The target is available even when the current build has the LabVIEW option
disabled. It uses separate build directories for Debug and Release because
their prebuilt dependencies differ. Both SDK builds inherit `DIGITIZER_API_BUILD_LABVIEW_WRAP`
from the main build.

The default Windows x64 output is
`<build>/digitizer-api/win64/{Debug,Release}/`. Each configuration contains
`include/` and `lib/`, plus `labview/` when the wrapper is enabled. On Linux, the platform directory is
`linux`. Set `DIGITIZER_API_PACKAGE_DIR` to override the output root.

Copy the entire `digitizer-api` directory into `Digitizer_API_examples`.
The C++ example uses the SDK configuration directory. The native LabVIEW example
opens `Digitizer_API_examples/labview/Acquire.vi` and uses the Release LabVIEW
component. See `Digitizer_API_examples/docs/README_LABVIEW_ENG.md` or `Digitizer_API_examples/docs/README_LABVIEW_RU.md` for setup and usage.

## NI documentation

- [Configuring the Call Library Function Node](https://www.ni.com/docs/en-US/bundle/labview/page/configuring-the-call-library-function-node.html)
- [Using arrays and strings in the Call Library Function Node](https://www.ni.com/docs/en-US/bundle/labview/page/using-arrays-and-strings-in-the-call-library-function-node.html)
