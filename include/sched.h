#pragma once

#include <stddef.h>
#include <sys/types.h>
#include "types.h"

extern Partitions parts;

void create_cgroup();

void add_process_to_cgroup(pid_t pid);

size_t calculate_number_of_cycles(double freq, double period, double frac);

void set_partition_timer();
void stop_partition(int sig);
void partition_switch(int sig);

void init_sched(const char *JSONpath);
