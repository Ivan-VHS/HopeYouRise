#define _POSIX_C_SOURCE 200809L
#include "hyr/hyr_host_linux.h"
#if defined(__linux__)
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
int main(void){
    HyrLinuxInputDevice input;HyrLinuxProcess process;HyrLinuxInputEvent raw={0};HyrInputEvent normalized;
    char *args[]={"true",NULL};int finished=0,exit_code=-1;unsigned attempts;uint64_t first=0u,second=0u;
    assert(hyr_linux_monotonic_now_ns(&first)==HYR_HOST_LINUX_OK);assert(hyr_linux_monotonic_now_ns(&second)==HYR_HOST_LINUX_OK);assert(first!=0u&&second>=first);
    assert(hyr_linux_input_open(&input,"/path/that/does/not/exist")==HYR_HOST_LINUX_IO);
    raw.kind=HYR_LINUX_INPUT_KEY;raw.pressed=1u;
    assert(hyr_linux_input_normalize(&raw,0u,1u,12u,1u,7u,HYR_INPUT_EVENT_BUTTON,&normalized)==HYR_HOST_LINUX_OK);
    assert(normalized.tick==12u&&normalized.sequence==1u&&normalized.device_generation==1u&&normalized.control==7u&&normalized.value==1);
    raw.kind=HYR_LINUX_INPUT_ABSOLUTE;raw.value=-1234;
    assert(hyr_linux_input_normalize(&raw,0u,1u,13u,2u,1u,HYR_INPUT_EVENT_AXIS,&normalized)==HYR_HOST_LINUX_OK);assert(normalized.value==-1234);
    raw.kind=HYR_LINUX_INPUT_SYNCHRONIZATION;
    assert(hyr_linux_input_normalize(&raw,0u,1u,14u,3u,1u,HYR_INPUT_EVENT_AXIS,&normalized)==HYR_HOST_LINUX_UNSUPPORTED);
    assert(hyr_linux_drop_privileges((uint32_t)getuid(),(uint32_t)getgid())==HYR_HOST_LINUX_OK);
    assert(hyr_linux_process_spawn("true",args,NULL,&process)==HYR_HOST_LINUX_OK);
    for(attempts=0u;attempts<1000u&&!finished;++attempts){struct timespec delay={0,1000000L};assert(hyr_linux_process_poll(&process,&finished,&exit_code)==HYR_HOST_LINUX_OK);if(!finished)(void)nanosleep(&delay,NULL);}
    assert(finished==1&&exit_code==0);puts("HYR Linux host tests passed");return 0;
}
#else
int main(void){return 0;}
#endif
