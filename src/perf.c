#include <fcntl.h>
#include <linux/perf_event.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

int open_cycles_perf_ctr(pid_t pid, size_t cyclesThreshold) {
    struct perf_event_attr attrs = {
        .type = PERF_TYPE_HARDWARE,
        .read_format = 0,
        .size = sizeof(struct perf_event_attr),
        .config = PERF_COUNT_HW_REF_CPU_CYCLES,
        .sample_period = cyclesThreshold,
        .disabled = 1,
        .exclude_kernel = 0,    // Count kernel mode cycles
        .exclude_hv = 1         // Exclude hypervisor cycles
    };

    int fd;

    if ( (fd = syscall( SYS_perf_event_open, &attrs, pid, -1, -1, 0)) == -1 ) {
        perror("Error calling perf_event_open");
    }

    fcntl(fd, F_SETFL, O_ASYNC);
    fcntl(fd, F_SETOWN, getpid());

    return fd;
}

void start_cycles_perf_ctr(int fd) {
    ioctl(fd, PERF_EVENT_IOC_RESET, 0);
    ioctl(fd, PERF_EVENT_IOC_ENABLE, 0);
}

void stop_cycles_perf_ctr(int fd) {
    ioctl(fd, PERF_EVENT_IOC_DISABLE, 0);
    //ioctl(fd, PERF_EVENT_IOC_RESET, 0);
}
