#include <fcntl.h>
#include <linux/perf_event.h>
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "state.h"
#include "perf.h"

static int core_cycles_fd, cycles_fd;

int open_core_cycles_perf_ctr(pid_t pid, size_t cyclesThreshold) {
    struct perf_event_attr attrs = {
        .type = PERF_TYPE_HARDWARE,
        .read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
        .size = sizeof(struct perf_event_attr),
        .config = PERF_COUNT_HW_CPU_CYCLES,
        //.sample_period = cyclesThreshold,
        .disabled = 1,
        .exclude_kernel = 1,    // Count kernel mode cycles
        .exclude_hv = 1         // Exclude hypervisor cycles
    };

    int fd;

    if ( (fd = syscall( SYS_perf_event_open, &attrs, -1, CORE, -1, 0)) == -1 ) {
        perror("Error calling perf_event_open");
    }

    fcntl(fd, F_SETFL, O_ASYNC);
    fcntl(fd, F_SETOWN, getpid());

    return fd;
}

int open_pid_cycles_perf_ctr(pid_t pid, size_t cyclesThreshold) {
    struct perf_event_attr attrs = {
        .type = PERF_TYPE_HARDWARE,
        .read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
        .size = sizeof(struct perf_event_attr),
        .config = PERF_COUNT_HW_CPU_CYCLES,
        //.sample_period = cyclesThreshold,
        .disabled = 1,
        .exclude_kernel = 1,    // Count kernel mode cycles
        .exclude_hv = 1         // Exclude hypervisor cycles
    };

    int fd;

    if ( (fd = syscall( SYS_perf_event_open, &attrs, 0, -1, -1, 0)) == -1 ) {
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

void create_new_cycle_ctr(pid_t pid, size_t cyclesThreshold) {
    core_cycles_fd = open_core_cycles_perf_ctr(pid, cyclesThreshold);
    cycles_fd = open_pid_cycles_perf_ctr(pid, cyclesThreshold);
}

void start_cycle_ctr() {
    start_cycles_perf_ctr(cycles_fd);
    start_cycles_perf_ctr(core_cycles_fd);
}

void stop_cycle_ctr() {
    stop_cycles_perf_ctr(cycles_fd);
    stop_cycles_perf_ctr(core_cycles_fd);
}

void destroy_cycle_ctr() {
    close(cycles_fd);
    close(core_cycles_fd);
}

ReadResult read_core_cycles() {
    ReadResult result;

    if ( read(core_cycles_fd, &result, sizeof(ReadResult)) < 0 ) {
        perror("Error reading cycles from performance counter");
    }
    printf("Core Cycles: %lu (Enabled for %lu | Running for %lu)\n", result.value, result.time_enable, result.time_running);
    ioctl(core_cycles_fd, PERF_EVENT_IOC_RESET, 0);
    return result;
}

ReadResult read_pid_cycles() {
    ReadResult result;

    if ( read(cycles_fd, &result, sizeof(ReadResult)) < 0 ) {
        perror("Error reading cycles from performance counter");
    }
    printf("PID Cycles: %lu (Enabled for %lu | Running for %lu)\n", result.value, result.time_enable, result.time_running);
    ioctl(cycles_fd, PERF_EVENT_IOC_RESET, 0);
    return result;
}
