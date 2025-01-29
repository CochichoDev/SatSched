#pragma once

#include <stddef.h>
#include <aio.h>

int open_cycles_perf_ctr(pid_t pid, size_t cyclesThreshold);
void start_cycles_perf_ctr(int fd);
void stop_cycles_perf_ctr(int fd);
