#include "hyr/hyr_host_win32.h"
#if defined(_WIN32)
#include <string.h>
HyrHostWin32Status hyr_win32_register_raw_keyboard(HWND hwnd){
    RAWINPUTDEVICE device;if(hwnd==NULL||!IsWindow(hwnd))return HYR_HOST_WIN32_INVALID;
    memset(&device,0,sizeof(device));device.usUsagePage=0x01u;device.usUsage=0x06u;device.dwFlags=0u;device.hwndTarget=hwnd;
    return RegisterRawInputDevices(&device,1u,sizeof(device))?HYR_HOST_WIN32_OK:HYR_HOST_WIN32_IO;
}
HyrHostWin32Status hyr_win32_monotonic_now_ns(uint64_t *out){
    LARGE_INTEGER counter,frequency;uint64_t ticks,hz,whole,remainder,fraction,base;
    if(out==NULL)return HYR_HOST_WIN32_INVALID;*out=0u;
    if(!QueryPerformanceFrequency(&frequency)||frequency.QuadPart<=0||!QueryPerformanceCounter(&counter)||counter.QuadPart<0)return HYR_HOST_WIN32_IO;
    ticks=(uint64_t)counter.QuadPart;hz=(uint64_t)frequency.QuadPart;whole=ticks/hz;remainder=ticks%hz;
    if(whole>UINT64_MAX/UINT64_C(1000000000)||remainder>UINT64_MAX/UINT64_C(1000000000))return HYR_HOST_WIN32_IO;
    fraction=(remainder*UINT64_C(1000000000))/hz;base=whole*UINT64_C(1000000000);
    if(base>UINT64_MAX-fraction)return HYR_HOST_WIN32_IO;*out=base+fraction;return HYR_HOST_WIN32_OK;
}
HyrHostWin32Status hyr_win32_raw_keyboard_to_hyr(const RAWINPUT *raw,const HyrWin32KeyBinding *bindings,size_t count,uint32_t device_index,uint32_t generation,uint64_t tick,uint64_t sequence,HyrInputEvent *out){
    size_t i;const HyrWin32KeyBinding *binding=NULL;
    if(raw==NULL||out==NULL||device_index>=HYR_INPUT_MAX_DEVICES||generation==0u||sequence==0u||(bindings==NULL&&count!=0u)||count>HYR_WIN32_MAX_KEY_BINDINGS)return HYR_HOST_WIN32_INVALID;
    if(raw->header.dwType!=RIM_TYPEKEYBOARD)return HYR_HOST_WIN32_UNSUPPORTED;
    for(i=0u;i<count;++i){if(bindings[i].reserved!=0u||bindings[i].hyr_control>=32u)return HYR_HOST_WIN32_INVALID;if(bindings[i].virtual_key==raw->data.keyboard.VKey)binding=&bindings[i];}
    if(binding==NULL)return HYR_HOST_WIN32_NOT_FOUND;
    {HyrInputEvent event={0};event.tick=tick;event.sequence=sequence;event.device_index=device_index;event.device_generation=generation;event.control=binding->hyr_control;event.value=(raw->data.keyboard.Flags&RI_KEY_BREAK)==0u?1:0;event.kind=HYR_INPUT_EVENT_BUTTON;*out=event;}
    return HYR_HOST_WIN32_OK;
}
#endif
