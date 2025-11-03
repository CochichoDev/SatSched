#include <assert.h>
#include <bits/time.h>
#include <bits/types/sigset_t.h>
#include <bits/types/struct_timeval.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#include "cJSON.h"
#include "perf.h"
#include "state.h"
#include "comm.h"
#include "parse.h"
#include "sched.h"

#define TRUE 1
#define FALSE 0

static void charge(uint64_t cycles) {
    for (volatile uint64_t i = 0; i < cycles; i++);
}

int main(int argc, char **argv) {
    while(1) sleep(1);
    char client_path[512];
    char hostname[256];
    gethostname(hostname, sizeof(hostname)-1);

    sprintf(client_path, "/tmp/satsched/%s", hostname);

    create_bind_socket(client_path);

    CORE = recv_core_num();

#ifdef LOG
    close(1);
    open(LOG_PATH, O_WRONLY | O_CREAT | O_SYNC);
#endif

    REAL_TIME = 0;
    if ( argc > 2 ) {
        setenv("LD_PRELOAD", argv[2], 1);
        REAL_TIME = 0;
    }

    init_sched(argv[1]);

    /*
    uint64_t max_cycles = calculate_number_of_cycles(parts.freq, parts.period, parts.partitions[0].load);
    */
    while (1) {
        charge(0xFFFFFFF);
        /*
        if ( cycles >= max_cycles ) partition_switch(0);
        */
        send_log_packet(0, 0);
    }

    return 0;
}
