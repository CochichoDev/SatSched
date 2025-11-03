#define _GNU_SOURCE
#include <sys/types.h>

#include <dlfcn.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <time.h>
#include <linux/perf_event.h>
#include <x86intrin.h>
#include <unistd.h>

#define CGROUP_PATH     "/sys/fs/cgroup/satsched/cgroup.procs"

//#define DEBUG

struct cntrs {
    pid_t pid[120];
    int fd[120];
    size_t num;
} cntr;

/*
__attribute__((constructor))
void disable_buffering() {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
}
*/

void open_perf_event_for_cycles() {
    FILE *cgroup_fp = fopen(CGROUP_PATH, "r");
    if ( !cgroup_fp ) {
        perror("Error opening satsched cgroup");
        exit(1);
    }

    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.cgroup = 1;
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = PERF_COUNT_HW_CPU_CYCLES; // Select ref-cycles
    attr.disabled = 1;  // Start disabled
    attr.exclude_kernel = 1; // Ignore kernel cycles
    attr.exclude_hv = 1; // Ignore hypervisor cycles

    pid_t pid;
    while ( fscanf(cgroup_fp, "%d", &pid) != EOF ) {
        cntr.pid[cntr.num] = pid;
        cntr.fd[cntr.num] = syscall(SYS_perf_event_open, &attr, pid, -1, -1, 0);

        if (cntr.fd[cntr.num] == -1) {
            perror("Error opening perf event on a partition");
            exit(1);
        }

        cntr.num++;
    }

    for ( size_t idx = 0 ; idx < cntr.num ; idx++ ) {
        ioctl(cntr.fd[idx], PERF_EVENT_IOC_RESET, 0);
        ioctl(cntr.fd[idx], PERF_EVENT_IOC_ENABLE, 0);
    }

    fclose(cgroup_fp);
}

uint64_t read_perf_event_cycles() {
    uint64_t cycles = 0;

    uint64_t buf_cycles = 0;
    for ( size_t idx = 0 ; idx < cntr.num ; idx++ ) {
        read(cntr.fd[idx], &buf_cycles, sizeof(buf_cycles));
        cycles += buf_cycles;
    }

    return cycles;
}

void close_perf_event_for_cycles() {
    for ( size_t idx = 0 ; idx < cntr.num ; idx++ ) {
        close(cntr.fd[idx]);
    }
    cntr.num = 0;
}

int wait_cycles(uint64_t seconds, uint64_t useconds, uint64_t nseconds) {
    // Get target CPU frequency in MHz
    double freq = strtod(getenv("TARGET_FREQ"), NULL);
    
    // Convert sleep time to target cycle count
    uint64_t target_cycles = (freq * seconds * 1e6) + (freq * useconds) + (((double) freq / 1e3) * nseconds);

    open_perf_event_for_cycles();

    // Read initial TSC value
    uint64_t start_cycles = read_perf_event_cycles();
    uint64_t current_cycles;

    #ifdef DEBUG
    printf("Start sleeping for %lu...\n", target_cycles);
    #endif

    // Busy-wait loop to reach target cycles
    do {
        current_cycles = read_perf_event_cycles();
    } while ((current_cycles - start_cycles) < target_cycles);

    #ifdef DEBUG
    printf("Stop sleeping (%lu cycles)...\n", current_cycles - start_cycles);
    #endif

    close_perf_event_for_cycles();

    return 0;
}

int select(int nfds, fd_set *restrict readfds, fd_set *restrict writefds, fd_set *restrict exceptfds, struct timeval *restrict timeout) {
    if ( nfds == 0 && readfds == NULL && writefds == NULL && exceptfds == NULL) {
        return wait_cycles(timeout->tv_sec, timeout->tv_usec, 0);
    }

    int (*og_select)(int, fd_set *, fd_set *, fd_set *, const struct timeval *) = dlsym(RTLD_NEXT, "select");

    return og_select(nfds, readfds, writefds, exceptfds, timeout);
}

unsigned int sleep(unsigned int seconds) {
    return wait_cycles(seconds, 0, 0);
}

int clock_nanosleep(clockid_t clockid, int flags, const struct timespec *request, struct timespec *remain) {
    if ( flags == TIMER_ABSTIME ) {
        struct timespec start;
        clock_gettime(CLOCK_MONOTONIC, &start);
        int64_t sec = request->tv_sec - start.tv_sec;
        int64_t nsec = request->tv_nsec - start.tv_nsec;
        if ( nsec < 0 ) {
            nsec += 1e9;
            sec -= 1;
        }

        return wait_cycles(sec, 0, nsec);
    }

    int (*og_clock_nanosleep)(clockid_t, int, const struct timespec *, struct timespec *) =
        dlsym(RTLD_NEXT, "clock_nanosleep");

    return og_clock_nanosleep(clockid, flags, request, remain);
}

