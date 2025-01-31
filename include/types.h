#pragma once

#include <stdint.h>
#include <stddef.h>
#include <aio.h>

#define STOP 0
#define RUNNING 1

struct read_result {
    uint64_t value;
};

typedef struct {
    size_t id;
    char **func;
    char *path;
    uint32_t load;
    pid_t pid;
    uint8_t status;
} Partition;

typedef struct {
    Partition *partitions;
    double period;
    double freq;
    size_t num;
} Partitions;
