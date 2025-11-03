#pragma once

#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include "perf.h"

/* 
 * msg_type:
 *      TYPE_RTDATA -> To send usefull runtime data like partition switches, cycles and timestamps
 *      TYPE_CPU -> As the name suggests sends the associated CPU info (allocated core)
 */

enum msg_type {
    TYPE_RTDATA,
    TYPE_CPU
};

struct comm_packet {
    enum msg_type type;
    char data[256];
};

struct cpu_packet {
    enum msg_type type;
    int req;
    char hash[13];
    size_t core_num;
    struct timespec timestamp;
};

struct rtdata_packet {
    enum msg_type type;
    size_t id_prev;
    size_t id_next;
    uint64_t cycles;
    uint64_t cycles_est;
    uint64_t inactive_time;
    uint64_t measurement_period;
    uint64_t active_period;
    struct timespec timestamp;
};

int recv_core_num();
void send_log_packet(size_t prev, size_t next);
int create_bind_socket(char *id);
