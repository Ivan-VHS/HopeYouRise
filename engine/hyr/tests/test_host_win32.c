#include "hyr/hyr_host_win32.h"
#if defined(_WIN32)
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
    uint64_t a=0u,b=0u;RAWINPUT raw;HyrInputEvent event;const HyrWin32KeyBinding binding={0x41u,5u,0u};
    assert(hyr_win32_monotonic_now_ns(&a)==HYR_HOST_WIN32_OK);assert(hyr_win32_monotonic_now_ns(&b)==HYR_HOST_WIN32_OK);assert(a!=0u&&b>=a);
    memset(&raw,0,sizeof(raw));raw.header.dwType=RIM_TYPEKEYBOARD;raw.data.keyboard.VKey=0x41u;
    assert(hyr_win32_raw_keyboard_to_hyr(&raw,&binding,1u,0u,1u,9u,1u,&event)==HYR_HOST_WIN32_OK);
    assert(event.tick==9u&&event.sequence==1u&&event.device_generation==1u&&event.control==5u&&event.value==1);
    raw.data.keyboard.Flags=RI_KEY_BREAK;assert(hyr_win32_raw_keyboard_to_hyr(&raw,&binding,1u,0u,1u,10u,2u,&event)==HYR_HOST_WIN32_OK);assert(event.value==0);
    raw.header.dwType=RIM_TYPEMOUSE;assert(hyr_win32_raw_keyboard_to_hyr(&raw,&binding,1u,0u,1u,11u,3u,&event)==HYR_HOST_WIN32_UNSUPPORTED);
    puts("HYR Win32 host tests passed");return 0;
}
#else
int main(void){return 0;}
#endif
