#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#include "hyr/hyr_host_linux.h"
#if defined(__linux__)
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <linux/input.h>
extern char **environ;
HyrHostLinuxStatus hyr_linux_monotonic_now_ns(uint64_t *out_nanoseconds) {
    struct timespec now;
    if (out_nanoseconds == NULL) return HYR_HOST_LINUX_INVALID;
    *out_nanoseconds = 0u;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0 || now.tv_sec < 0 || now.tv_nsec < 0 || now.tv_nsec >= 1000000000L) return HYR_HOST_LINUX_IO;
    const uint64_t seconds = (uint64_t)now.tv_sec;
    const uint64_t nanos = (uint64_t)now.tv_nsec;
    if (seconds > (UINT64_MAX - nanos) / UINT64_C(1000000000)) return HYR_HOST_LINUX_OVERFLOW;
    *out_nanoseconds = seconds * UINT64_C(1000000000) + nanos;
    return HYR_HOST_LINUX_OK;
}
static uint64_t event_time_ns(const struct input_event *event) {
    uint64_t seconds=(uint64_t)event->input_event_sec, micros=(uint64_t)event->input_event_usec;
    if (seconds > (UINT64_MAX - micros*UINT64_C(1000))/UINT64_C(1000000000)) return UINT64_MAX;
    return seconds*UINT64_C(1000000000)+micros*UINT64_C(1000);
}
static int queue_event(HyrLinuxInputDevice *device,const HyrLinuxInputEvent *event) {
    size_t tail;
    if(device->queue_count>=HYR_LINUX_INPUT_QUEUE_CAPACITY)return 0;
    tail=(device->queue_head+device->queue_count)%HYR_LINUX_INPUT_QUEUE_CAPACITY;
    device->queue[tail]=*event; ++device->queue_count; return 1;
}
HyrHostLinuxStatus hyr_linux_input_open(HyrLinuxInputDevice *device,const char *path) {
    struct stat info; unsigned long bits[(EV_MAX/(sizeof(unsigned long)*8u))+1u]; int fd, supported;
    if(device==NULL||path==NULL||path[0]=='\0')return HYR_HOST_LINUX_INVALID;
    memset(device,0,sizeof(*device)); device->fd=-1; fd=open(path,O_RDONLY|O_NONBLOCK|O_CLOEXEC);
    if(fd<0)return HYR_HOST_LINUX_IO;
    if(fstat(fd,&info)!=0||!S_ISCHR(info.st_mode)){close(fd);return HYR_HOST_LINUX_INVALID;}
    memset(bits,0,sizeof(bits));
    if(ioctl(fd,EVIOCGBIT(0,sizeof(bits)),bits)<0){close(fd);return HYR_HOST_LINUX_IO;}
    supported=((bits[EV_KEY/(sizeof(unsigned long)*8u)]&(1ul<<(EV_KEY%(sizeof(unsigned long)*8u))))!=0ul)||
      ((bits[EV_REL/(sizeof(unsigned long)*8u)]&(1ul<<(EV_REL%(sizeof(unsigned long)*8u))))!=0ul)||
      ((bits[EV_ABS/(sizeof(unsigned long)*8u)]&(1ul<<(EV_ABS%(sizeof(unsigned long)*8u))))!=0ul);
    if(!supported){close(fd);return HYR_HOST_LINUX_UNSUPPORTED;} device->fd=fd; return HYR_HOST_LINUX_OK;
}
HyrHostLinuxStatus hyr_linux_input_poll(HyrLinuxInputDevice *device,int timeout_ms,HyrLinuxInputEvent *out_event) {
    struct pollfd descriptor; struct input_event raw[16]; ssize_t bytes; size_t count,i; int result;
    if(device==NULL||out_event==NULL||device->fd<0||timeout_ms < -1)return HYR_HOST_LINUX_INVALID;
    if(device->queue_count!=0u){*out_event=device->queue[device->queue_head];device->queue_head=(device->queue_head+1u)%HYR_LINUX_INPUT_QUEUE_CAPACITY;--device->queue_count;return HYR_HOST_LINUX_OK;}
    descriptor.fd=device->fd;descriptor.events=POLLIN;descriptor.revents=0;
    do{result=poll(&descriptor,1u,timeout_ms);}while(result<0&&errno==EINTR);
    if(result==0)return HYR_HOST_LINUX_BUSY;
    if(result<0||(descriptor.revents&(POLLERR|POLLHUP|POLLNVAL))!=0)return HYR_HOST_LINUX_IO;
    do{bytes=read(device->fd,raw,sizeof(raw));}while(bytes<0&&errno==EINTR);
    if(bytes<0&&(errno==EAGAIN||errno==EWOULDBLOCK))return HYR_HOST_LINUX_BUSY;
    if(bytes<=0||(size_t)bytes%sizeof(struct input_event)!=0u)return HYR_HOST_LINUX_IO;
    count=(size_t)bytes/sizeof(struct input_event);
    for(i=0u;i<count;++i){
        HyrLinuxInputEvent event={0}; event.timestamp_ns=event_time_ns(&raw[i]); event.type=raw[i].type; event.code=raw[i].code; event.value=raw[i].value;
        if(raw[i].type==EV_SYN){event.kind=HYR_LINUX_INPUT_SYNCHRONIZATION;if(raw[i].code==SYN_DROPPED){++device->dropped_events;device->queue_count=0u;device->queue_head=0u;continue;}}
        else if(raw[i].type==EV_KEY){event.kind=HYR_LINUX_INPUT_KEY;event.pressed=(uint8_t)(raw[i].value==0?0u:1u);}
        else if(raw[i].type==EV_REL)event.kind=HYR_LINUX_INPUT_RELATIVE;
        else if(raw[i].type==EV_ABS)event.kind=HYR_LINUX_INPUT_ABSOLUTE;
        else continue;
        if(!queue_event(device,&event))return HYR_HOST_LINUX_OVERFLOW;
    }
    if(device->queue_count==0u)return HYR_HOST_LINUX_BUSY;
    *out_event=device->queue[device->queue_head];device->queue_head=(device->queue_head+1u)%HYR_LINUX_INPUT_QUEUE_CAPACITY;--device->queue_count;return HYR_HOST_LINUX_OK;
}
void hyr_linux_input_close(HyrLinuxInputDevice *device){if(device==NULL)return;if(device->fd>=0)(void)close(device->fd);memset(device,0,sizeof(*device));device->fd=-1;}
HyrHostLinuxStatus hyr_linux_input_normalize(const HyrLinuxInputEvent *source,uint32_t device_index,uint32_t device_generation,uint64_t tick,uint64_t sequence,uint32_t control,uint8_t kind,HyrInputEvent *out_event){
    if(source==NULL||out_event==NULL||device_index>=HYR_INPUT_MAX_DEVICES||device_generation==0u||sequence==0u||control>=32u||
       (kind!=HYR_INPUT_EVENT_BUTTON&&kind!=HYR_INPUT_EVENT_AXIS))return HYR_HOST_LINUX_INVALID;
    if((source->kind==HYR_LINUX_INPUT_KEY&&kind!=HYR_INPUT_EVENT_BUTTON)||
       ((source->kind==HYR_LINUX_INPUT_RELATIVE||source->kind==HYR_LINUX_INPUT_ABSOLUTE)&&(kind!=HYR_INPUT_EVENT_AXIS||control>=2u))||
       source->kind==HYR_LINUX_INPUT_SYNCHRONIZATION)return HYR_HOST_LINUX_UNSUPPORTED;
    {int32_t value=source->kind==HYR_LINUX_INPUT_KEY?(source->pressed!=0u?1:0):source->value;
     if(kind==HYR_INPUT_EVENT_AXIS&&(value<INT16_MIN||value>INT16_MAX))return HYR_HOST_LINUX_INVALID;
     HyrInputEvent event={0};event.tick=tick;event.sequence=sequence;event.device_index=device_index;event.device_generation=device_generation;event.control=control;event.value=value;event.kind=kind;*out_event=event;}
    return HYR_HOST_LINUX_OK;
}
HyrHostLinuxStatus hyr_linux_process_spawn(const char *executable,char *const argv[],char *const envp[],HyrLinuxProcess *out_process){
    pid_t pid;int status;if(executable==NULL||executable[0]=='\0'||argv==NULL||argv[0]==NULL||out_process==NULL)return HYR_HOST_LINUX_INVALID;
    memset(out_process,0,sizeof(*out_process));status=posix_spawnp(&pid,executable,NULL,NULL,argv,envp!=NULL?envp:environ);if(status!=0)return HYR_HOST_LINUX_IO;
    out_process->process_id=(int64_t)pid;out_process->state=1u;return HYR_HOST_LINUX_OK;
}
HyrHostLinuxStatus hyr_linux_process_poll(HyrLinuxProcess *process,int *finished,int *exit_code){
    int wait_status;pid_t result;if(process==NULL||finished==NULL||exit_code==NULL||process->process_id<=0)return HYR_HOST_LINUX_INVALID;
    *finished=0;*exit_code=0;if(process->state==2u){*finished=1;*exit_code=process->exit_code;return HYR_HOST_LINUX_OK;}
    do{result=waitpid((pid_t)process->process_id,&wait_status,WNOHANG);}while(result<0&&errno==EINTR);if(result==0)return HYR_HOST_LINUX_OK;if(result<0)return HYR_HOST_LINUX_IO;
    if(WIFEXITED(wait_status))process->exit_code=WEXITSTATUS(wait_status);else if(WIFSIGNALED(wait_status))process->exit_code=128+WTERMSIG(wait_status);else return HYR_HOST_LINUX_BUSY;
    process->state=2u;*finished=1;*exit_code=process->exit_code;return HYR_HOST_LINUX_OK;
}
HyrHostLinuxStatus hyr_linux_process_terminate(HyrLinuxProcess *process){if(process==NULL||process->process_id<=0)return HYR_HOST_LINUX_INVALID;if(process->state==2u)return HYR_HOST_LINUX_OK;if(kill((pid_t)process->process_id,SIGTERM)!=0&&errno!=ESRCH)return HYR_HOST_LINUX_IO;return HYR_HOST_LINUX_OK;}
HyrHostLinuxStatus hyr_linux_drop_privileges(uint32_t uid,uint32_t gid){
    uid_t target_uid=(uid_t)uid;gid_t target_gid=(gid_t)gid;
    if((uint32_t)target_uid!=uid||(uint32_t)target_gid!=gid)return HYR_HOST_LINUX_INVALID;
    if(geteuid()==target_uid&&getegid()==target_gid)return HYR_HOST_LINUX_OK;
    if(geteuid()!=0)return HYR_HOST_LINUX_UNSUPPORTED;
    if(setgroups(0u,NULL)!=0||setgid(target_gid)!=0||setuid(target_uid)!=0)return HYR_HOST_LINUX_IO;
    if(geteuid()!=target_uid||getuid()!=target_uid||getegid()!=target_gid||getgid()!=target_gid)return HYR_HOST_LINUX_IO;return HYR_HOST_LINUX_OK;
}
#endif
