#pragma once

#include <stddef.h>
#include <stdint.h>
#include <aio.h>

typedef struct {
    uint64_t value;
    uint64_t time_enable;
    uint64_t time_running;
} ReadResult;

void create_new_cycle_ctr(pid_t pid, size_t cyclesThreshold);
void destroy_cycle_ctr();
void start_cycle_ctr();
void stop_cycle_ctr();
ReadResult read_pid_cycles();
ReadResult read_core_cycles();
