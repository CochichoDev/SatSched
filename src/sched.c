#include <bits/time.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "state.h"
#include "global.h"
#include "types.h"
#include "perf.h"
#include "comm.h"
#include "parse.h"

#define CGROUP_PATH     "/sys/fs/cgroup/satsched"
#define CGROUP_PROCS    CGROUP_PATH"/cgroup.procs"

static size_t activePartition;
Partitions parts;

void create_cgroup() {
    if ( mkdir(CGROUP_PATH, 0775) ) {
        perror("Error creating cgroup directory");
        exit(1);
    }

    FILE *fp = fopen(CGROUP_PATH"/cgroup.subtree_control", "w");
    if ( !fp ) {
        perror("Error opening cgroup controller file");
    }
    fprintf(fp, "+cpu\n");
    fclose(fp);
}

void add_process_to_cgroup(pid_t pid) {
    int fd = open(CGROUP_PROCS, O_WRONLY | O_CREAT);

    if ( fd == -1 ) {
        perror("Error opening cgroup.procs file");
    }

    char buf[16];
    snprintf(buf, sizeof(buf), "%d", pid);
    if ( write(fd, buf, strlen(buf)) < 0 ) {
        perror("Error writing new pid to cgroup.procs");
        close(fd);
        exit(1);
    }
    close(fd);
}

size_t calculate_number_of_cycles(double freq, double period, double frac) {
    return (freq * 1e6 * period * (frac/100.0));
}

void set_partition_timer() {
    struct itimerval timer = {
        .it_value = {
            .tv_sec = (size_t) (parts.period * (parts.partitions[activePartition].load / 100.0))
        }
    };
    timer.it_value.tv_usec = ((parts.period * (parts.partitions[activePartition].load / 100.0)) - timer.it_value.tv_sec) * 1e6;
    setitimer(CLOCK_REALTIME, &timer, NULL);
}

void stop_partition(int sig) {
    stop_cycle_ctr();
    //kill(parts.partitions[activePartition].pid, SIGSTOP);
    //parts.partitions[activePartition].status = STOP;

    #ifdef DEBUG
    printf("Number of cycles counted: %lu\n", read_cycles());
    #endif
    destroy_cycle_ctr();
}

void partition_switch(int sig) {
    if ( parts.partitions[activePartition].status == RUNNING ) {
        stop_partition(sig);
    }

    #ifdef DEBUG
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);
    printf("Changing partition... %ld->", activePartition);
    #endif
    int prev = activePartition;
    activePartition = (activePartition + 1) % parts.num;
    send_log_packet(prev, activePartition);
    #ifdef DEBUG
    printf("%ld at time %lds %ldms\n", activePartition, time.tv_sec, time.tv_nsec);
    #endif

    create_new_cycle_ctr(
        parts.partitions[activePartition].pid, 
        calculate_number_of_cycles(parts.freq, parts.period, parts.partitions[activePartition].load));

    start_cycle_ctr();
    //parts.partitions[activePartition].status = RUNNING;
    //kill(parts.partitions[activePartition].pid, SIGCONT);
}

void init_sched(const char *JSONpath) {
    parse_JSON(JSONpath, &parts);

    char freq[20];
    sprintf(freq, "%f", parts.freq);
    setenv("TARGET_FREQ", freq, 1);

    //create_cgroup();
    //add_process_to_cgroup(getpid());
    parts.partitions[0].pid = getpid();
    parts.partitions[0].load = 1;
    /*
    for ( size_t i = 0; i < parts.num; i++ ) {
        parts.partitions[i].pid = fork();
        if ( parts.partitions[i].pid == 0 ) {
            //kill(getpid(), SIGSTOP);
            if ( execve(parts.partitions[i].path, parts.partitions[i].func, __environ) == -1 ) {
                perror("Error executing application");
                printf("At %s\n", parts.partitions[i].path);
                exit(-1);
            }
        } else {
            //parts.partitions[i].status = STOP;
            add_process_to_cgroup(parts.partitions[i].pid);
        }
    }
    */

    activePartition = 0;

    /*
    struct sigaction switch_action = {
        .sa_handler = partition_switch,
        .sa_flags = SA_RESTART
    };

    sigaction(SIGIO, &switch_action, NULL);
    */

    //waitpid(parts.partitions[activePartition].pid, NULL, WUNTRACED);
    create_new_cycle_ctr(
        parts.partitions[activePartition].pid, 
        calculate_number_of_cycles(parts.freq, parts.period, parts.partitions[activePartition].load)
    );

    start_cycle_ctr();
    parts.partitions[activePartition].status = RUNNING;

    /* Initialize state */
    clock_gettime(CLOCK_MONOTONIC, &full_time);
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &active_time);

    //kill(parts.partitions[activePartition].pid, SIGCONT);
}
