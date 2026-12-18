#pragma once

#include <stdint.h>

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(DIGITIZER_LABVIEW_BUILD)
#define DIGITIZER_LABVIEW_API __declspec(dllexport)
#else
#define DIGITIZER_LABVIEW_API __declspec(dllimport)
#endif
#else
#define DIGITIZER_LABVIEW_API
#endif

#ifdef _WIN32
#define DIGITIZER_LABVIEW_CALL __cdecl
#else
#define DIGITIZER_LABVIEW_CALL
#endif

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum digitizer_lv_status
    {
        DIGITIZER_LV_OK = 0,
        DIGITIZER_LV_INVALID_ARGUMENT = 1,
        DIGITIZER_LV_BUFFER_TOO_SMALL = 2,
        DIGITIZER_LV_NOT_FOUND = 3,
        DIGITIZER_LV_OPERATION_FAILED = 4,
        DIGITIZER_LV_INVALID_VALUE = 5,
        DIGITIZER_LV_TIMEOUT = 6,
        DIGITIZER_LV_BUSY = 7,
        DIGITIZER_LV_EXCEPTION = 100
    } digitizer_lv_status;

    typedef enum digitizer_lv_configuration_status
    {
        DIGITIZER_LV_CONFIG_FILE_OPEN_ERROR = 0,
        DIGITIZER_LV_CONFIG_FILE_FORMAT_INVALID = 1,
        DIGITIZER_LV_CONFIG_SCHEMA_NOT_INITIALIZED = 2,
        DIGITIZER_LV_CONFIG_SETTINGS_SCHEMA_MISMATCH = 3,
        DIGITIZER_LV_CONFIG_DEVICE_NOT_READY = 4,
        DIGITIZER_LV_CONFIG_APPLIED = 5
    } digitizer_lv_configuration_status;

    typedef enum digitizer_lv_event_mask
    {
        DIGITIZER_LV_EVENT_DATA = 1,
        DIGITIZER_LV_EVENT_BATCH = 2,
        DIGITIZER_LV_EVENT_DISCOVERY = 4,
        DIGITIZER_LV_EVENT_DIAGNOSTICS = 8,
        DIGITIZER_LV_EVENT_TELEMETRY = 16
    } digitizer_lv_event_mask;

    typedef enum digitizer_lv_firmware_type
    {
        DIGITIZER_LV_FW_DEVICE = 0,
        DIGITIZER_LV_FW_PHA = 1,
        DIGITIZER_LV_FW_PSD = 2,
        DIGITIZER_LV_FW_WAVEFORM = 3,
        DIGITIZER_LV_FW_SPECTRUM = 4
    } digitizer_lv_firmware_type;

    /* All calls must run on the same thread (LabVIEW: Run in UI thread).
     * One active session per process. A handle is an opaque U64 token, never a pointer.
     * Strings are UTF-8, NUL terminated. required_size includes the NUL byte.
     * BUFFER_TOO_SMALL permits retry; polling never consumes an event on that status.
     * Do not mix this DLL with other DigitizerInteractor instances in the same process.
     */
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_create(uint64_t *handle);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_destroy(uint64_t handle);

    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_last_error(uint64_t handle, char *buffer, uint32_t buffer_size,
                                                                                              uint32_t *required_size);

    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_device_headers_json(uint64_t handle, char *buffer, uint32_t buffer_size,
                                                                                                       uint32_t *required_size);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_devices_json(uint64_t handle, char *buffer, uint32_t buffer_size,
                                                                                                uint32_t *required_size);

    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_connect(uint64_t handle, int64_t device_id);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_disconnect(uint64_t handle, int64_t device_id);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_set_device_ip(uint64_t handle, int64_t device_id, const char *ip_address,
                                                                                             const char *gateway, const char *subnet_mask);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_reset_device_network_settings(uint64_t handle, uint32_t device_id);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_device_diagnostics_json(uint64_t handle, int64_t device_id, char *buffer,
                                                                                                           uint32_t buffer_size, uint32_t *required_size);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_fw_type_names_json(uint64_t handle, int64_t device_id, char *buffer,
                                                                                                      uint32_t buffer_size, uint32_t *required_size);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_set_event_subscriptions(uint64_t handle, uint32_t mask,
                                                                                                       int32_t preserve_batches);

    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_is_connected(uint64_t handle, int64_t device_id, int32_t *connected);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_start_measure(uint64_t handle, int64_t device_id);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_stop_measure(uint64_t handle, int64_t device_id);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_is_measuring(uint64_t handle, int64_t device_id, int32_t *measuring);

    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_fw_type_to_name(uint64_t handle, int32_t firmware_type, char *buffer,
                                                                                               uint32_t buffer_size, uint32_t *required_size);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_fw_name_to_type(uint64_t handle, const char *firmware_type_name,
                                                                                               int32_t *firmware_type);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_fw_types_json(uint64_t handle, int64_t device_id, char *buffer,
                                                                                                 uint32_t buffer_size, uint32_t *required_size);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_setting_names_json(uint64_t handle, int64_t device_id,
                                                                                                      const char *firmware_type_name, char *buffer,
                                                                                                      uint32_t buffer_size, uint32_t *required_size);

    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_firmware_settings_json(uint64_t handle, int64_t device_id, char *buffer,
                                                                                                          uint32_t buffer_size, uint32_t *required_size);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_setting_json(uint64_t handle, int64_t device_id,
                                                                                                const char *firmware_type_name, const char *setting_name,
                                                                                                int32_t column, char *buffer, uint32_t buffer_size,
                                                                                                uint32_t *required_size);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_set_setting_json(uint64_t handle, int64_t device_id,
                                                                                                const char *firmware_type_name, const char *setting_name,
                                                                                                int32_t column, const char *value_json);

    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_device_channels(uint64_t handle, int64_t device_id, uint16_t *channels);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_download_settings(uint64_t handle, int64_t device_id);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_upload_settings(uint64_t handle, int64_t device_id);

    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_configuration_result_json(uint64_t handle, char *buffer,
                                                                                                             uint32_t buffer_size, uint32_t *required_size);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_write_configuration_file(uint64_t handle, int64_t device_id, const char *path);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_read_configuration_file(uint64_t handle, const char *path,
                                                                                                       int32_t *configuration_status);
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_apply_configuration_file(uint64_t handle, int64_t device_id, const char *path,
                                                                                                        int32_t *configuration_status);

    // Events are UTF-8 JSON. timeout_ms: 0..1000; TIMEOUT means no event.
    // Queue capacity: 1024 events; oldest events are dropped on overflow.
    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_poll_event_json(uint64_t handle, int32_t timeout_ms, char *buffer,
                                                                                               uint32_t buffer_size, uint32_t *required_size);

    DIGITIZER_LABVIEW_API digitizer_lv_status DIGITIZER_LABVIEW_CALL digitizer_get_queue_stats(uint64_t handle, uint32_t *pending, uint64_t *dropped);

#ifdef __cplusplus
}
#endif
