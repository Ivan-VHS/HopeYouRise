#ifndef HYR_HOST_LINUX_H
#define HYR_HOST_LINUX_H
#include "hyr_input.h"
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#if defined(__linux__)
#define HYR_LINUX_INPUT_QUEUE_CAPACITY 64u
typedef enum HyrHostLinuxStatus { HYR_HOST_LINUX_OK=0, HYR_HOST_LINUX_INVALID, HYR_HOST_LINUX_IO, HYR_HOST_LINUX_BUSY, HYR_HOST_LINUX_OVERFLOW, HYR_HOST_LINUX_UNSUPPORTED } HyrHostLinuxStatus;
typedef enum HyrLinuxInputKind { HYR_LINUX_INPUT_KEY=1, HYR_LINUX_INPUT_RELATIVE=2, HYR_LINUX_INPUT_ABSOLUTE=3, HYR_LINUX_INPUT_SYNCHRONIZATION=4 } HyrLinuxInputKind;
typedef struct HyrLinuxInputEvent { uint64_t timestamp_ns; int32_t value; uint16_t type; uint16_t code; uint8_t kind; uint8_t pressed; } HyrLinuxInputEvent;
typedef struct HyrLinuxInputDevice { int fd; uint32_t dropped_events; size_t queue_head; size_t queue_count; HyrLinuxInputEvent queue[HYR_LINUX_INPUT_QUEUE_CAPACITY]; } HyrLinuxInputDevice;
typedef struct HyrLinuxProcess { int64_t process_id; int32_t exit_code; uint32_t state; } HyrLinuxProcess;
/* CLOCK_MONOTONIC; input-event timestamps are telemetry only, not simulation time. */
HyrHostLinuxStatus hyr_linux_monotonic_now_ns(uint64_t *out_nanoseconds);
HyrHostLinuxStatus hyr_linux_input_open(HyrLinuxInputDevice *device, const char *path);
HyrHostLinuxStatus hyr_linux_input_poll(HyrLinuxInputDevice *device, int timeout_ms, HyrLinuxInputEvent *out_event);
void hyr_linux_input_close(HyrLinuxInputDevice *device);
/* The host assigns logical tick/sequence and explicitly maps hardware codes to HYR controls. */
HyrHostLinuxStatus hyr_linux_input_normalize(const HyrLinuxInputEvent *source, uint32_t device_index, uint32_t device_generation, uint64_t tick, uint64_t sequence, uint32_t hyr_control, uint8_t hyr_event_kind, HyrInputEvent *out_event);
HyrHostLinuxStatus hyr_linux_process_spawn(const char *executable, char *const argv[], char *const envp[], HyrLinuxProcess *out_process);
HyrHostLinuxStatus hyr_linux_process_poll(HyrLinuxProcess *process, int *out_finished, int *out_exit_code);
HyrHostLinuxStatus hyr_linux_process_terminate(HyrLinuxProcess *process);
HyrHostLinuxStatus hyr_linux_drop_privileges(uint32_t uid, uint32_t gid);
#endif
#ifdef __cplusplus
}
#endif
#endif
