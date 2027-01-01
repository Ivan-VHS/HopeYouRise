#define _POSIX_C_SOURCE 200809L
#include "hyr/hyr_host_linux.h"

#if defined(__linux__)
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

int main(void) {
    HyrLinuxInputDevice input;
    HyrLinuxProcess process;
    char *args[] = {"true", NULL};
    int finished = 0;
    int exit_code = -1;
    unsigned attempts;

    assert(hyr_linux_input_open(&input, "/path/that/does/not/exist") == HYR_HOST_LINUX_IO);
    assert(hyr_linux_drop_privileges((uint32_t)getuid(), (uint32_t)getgid()) == HYR_HOST_LINUX_OK);
    assert(hyr_linux_process_spawn("true", args, NULL, &process) == HYR_HOST_LINUX_OK);
    for (attempts = 0u; attempts < 1000u && !finished; ++attempts) {
        struct timespec delay = {0, 1000000L};
        assert(hyr_linux_process_poll(&process, &finished, &exit_code) == HYR_HOST_LINUX_OK);
        if (!finished) (void)nanosleep(&delay, NULL);
    }
    assert(finished == 1);
    assert(exit_code == 0);
    puts("HYR Linux host tests passed");
    return 0;
}
#else
int main(void) { return 0; }
#endif
