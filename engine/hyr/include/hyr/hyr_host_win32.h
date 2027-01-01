#ifndef HYR_HOST_WIN32_H
#define HYR_HOST_WIN32_H
#include "hyr_input.h"
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HYR_WIN32_MAX_KEY_BINDINGS 64u
typedef enum HyrHostWin32Status { HYR_HOST_WIN32_OK=0, HYR_HOST_WIN32_INVALID, HYR_HOST_WIN32_IO, HYR_HOST_WIN32_UNSUPPORTED, HYR_HOST_WIN32_NOT_FOUND } HyrHostWin32Status;
typedef struct HyrWin32KeyBinding { uint16_t virtual_key; uint8_t hyr_control; uint8_t reserved; } HyrWin32KeyBinding;
HyrHostWin32Status hyr_win32_register_raw_keyboard(HWND target_window);
HyrHostWin32Status hyr_win32_monotonic_now_ns(uint64_t *out_nanoseconds);
HyrHostWin32Status hyr_win32_raw_keyboard_to_hyr(const RAWINPUT *raw,const HyrWin32KeyBinding *bindings,size_t binding_count,uint32_t device_index,uint32_t device_generation,uint64_t tick,uint64_t sequence,HyrInputEvent *out_event);
#ifdef __cplusplus
}
#endif
#endif
#endif
