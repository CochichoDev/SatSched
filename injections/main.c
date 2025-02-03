#define _GNU_SOURCE

#include <dlfcn.h>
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

/*
int open_perf_event_for_ref_cycles() {
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = PERF_COUNT_HW_REF_CPU_CYCLES; // Select ref-cycles
    attr.disabled = 1;  // Start disabled
    attr.exclude_kernel = 1; // Ignore kernel cycles

    // Open the perf event for monitoring ref-cycles
    int fd = syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    if (fd == -1) {
        perror("Error opening perf event");
        return -1;
    }

    // Enable the perf event
    ioctl(fd, PERF_EVENT_IOC_ENABLE, 0);
    return fd;
}
*/

int wait_cycles(uint64_t seconds, uint64_t useconds, uint64_t nseconds) {
    #ifdef DEBUG
    printf("Start sleeping...\n");
    #endif

    // Get target CPU frequency in Hz
    double freq = strtod(getenv("TARGET_FREQ"), NULL);
    
    // Convert sleep time to target cycle count
    uint64_t target_cycles = (freq * seconds * 1e6) + (freq * useconds) + (((double) freq / 1e3) * nseconds);

    // Read initial TSC value
    uint64_t start_cycles = __rdtsc();
    uint64_t current_cycles;

    // Busy-wait loop to reach target cycles
    do {
        current_cycles = __rdtsc();
    } while ((current_cycles - start_cycles) < target_cycles);

    #ifdef DEBUG
    printf("Stop sleeping...\n");
    #endif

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
