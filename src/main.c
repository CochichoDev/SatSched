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
#include <time.h>
#include <unistd.h>

#include "cJSON.h"
#include "perf.h"
#include "state.h"

#define TRUE 1
#define FALSE 0

//#define DEBUG

#define CGROUP_PATH     "/sys/fs/cgroup/satsched"
#define CGROUP_PROCS    CGROUP_PATH"/cgroup.procs"

static uint8_t REAL_TIME = 0;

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
    stop_cycles_perf_ctr(cycles_fd);
    kill(parts.partitions[activePartition].pid, SIGSTOP);
    parts.partitions[activePartition].status = STOP;

    struct read_result result;
    read(cycles_fd, &result, sizeof(struct read_result));
    #ifdef DEBUG
    printf("Number of cycles counted: %lu\n", result.value);
    #endif
    close(cycles_fd);
}

void partition_switch(int sig) {
    if ( parts.partitions[activePartition].status == RUNNING ) {
        stop_partition(sig);
    }

    #ifdef DEBUG
    printf("Changing partition... %ld->", activePartition);
    #endif
    activePartition = (activePartition + 1) % parts.num;
    #ifdef DEBUG
    printf("%ld\n", activePartition);
    #endif

    cycles_fd = open_cycles_perf_ctr(
        parts.partitions[activePartition].pid, 
        calculate_number_of_cycles(parts.freq, parts.period, parts.partitions[activePartition].load)
    );

    if ( REAL_TIME ) {
        set_partition_timer();
    }
    start_cycles_perf_ctr(cycles_fd);
    parts.partitions[activePartition].status = RUNNING;
    kill(parts.partitions[activePartition].pid, SIGCONT);
}

void parse_JSON(const char *pathJSON) {
    char *jsonBuffer;

    FILE *jsonFile = fopen(pathJSON, "r");
    if ( !jsonFile ) {
        perror("Error opening JSON config file");
        exit(-1);
    }

    fseek(jsonFile, 0, SEEK_END);
    size_t sizeJSON = ftell(jsonFile);
    jsonBuffer = malloc(sizeJSON + 1);       // Allocate a buffer necessary for the whole file plus termination character
    fseek(jsonFile, 0, SEEK_SET);
    
    fread(jsonBuffer, sizeof(char), sizeJSON, jsonFile);
    fclose(jsonFile);

    jsonBuffer[sizeJSON] = '\0';

    cJSON *parsedData = cJSON_Parse(jsonBuffer);
    free(jsonBuffer);
    if ( parsedData == NULL ) {
        const char *errorMsg = cJSON_GetErrorPtr();
        if ( errorMsg != NULL ) {
            printf("cJSON Error: %s\n", errorMsg);
        }
        return;
    }
    
    const cJSON *system = cJSON_GetObjectItem(parsedData, "system");
    if ( cJSON_IsString(system) && system->valuestring != NULL ) {
        printf("System: %s\n", system->valuestring);
    }
    const cJSON *freq = cJSON_GetObjectItem(parsedData, "freq");
    if ( cJSON_IsNumber(freq) ) {
        parts.freq = freq->valuedouble;
        printf("Frequency: %f\n", parts.freq);
    }
    const cJSON *period = cJSON_GetObjectItem(parsedData, "period");
    if ( cJSON_IsNumber(period) ) {
        parts.period = period->valuedouble;
        printf("period: %f\n", parts.period);
    }
    const cJSON *partitions = cJSON_GetObjectItem(parsedData, "partitions");
    const cJSON *partition = NULL;
    if ( cJSON_IsArray(partitions) ) {
        printf("Partitions:\n");

        cJSON_ArrayForEach(partition, partitions) {
            parts.partitions = realloc(parts.partitions, sizeof(Partition)*(parts.num+1));
            parts.partitions[parts.num].func = NULL;
            const cJSON *id = cJSON_GetObjectItem(partition, "id");
            if ( cJSON_IsNumber(id) ) {
                parts.partitions[parts.num].id = id->valueint;
                printf("ID: %ld\n", parts.partitions[parts.num].id);
            }
            const cJSON *function = cJSON_GetObjectItem(partition, "function");
            if ( cJSON_IsArray(function) ) {
                const cJSON *string;
                size_t num = 0;
                printf("Function: \n");
                cJSON_ArrayForEach(string, function) {
                    parts.partitions[parts.num].func = realloc(
                        parts.partitions[parts.num].func, (num+2)*sizeof(char*));
                        
                    if ( cJSON_IsString(string) ) {
                        parts.partitions[parts.num].func[num] = malloc(strlen(string->valuestring) + 1);
                        strcpy(parts.partitions[parts.num].func[num], string->valuestring);
                        printf("%s ", parts.partitions[parts.num].func[num]);
                    }
                    num++;
                }
                parts.partitions[parts.num].func[num] = NULL;
            
                printf("\n");
            }
            const cJSON *path = cJSON_GetObjectItem(partition, "path");
            if ( cJSON_IsString(path) ) {
                parts.partitions[parts.num].path = malloc(strlen(path->valuestring) + 1);
                strcpy(parts.partitions[parts.num].path, path->valuestring);
                printf("Path: %s\n", parts.partitions[parts.num].path);
            }
            const cJSON *load = cJSON_GetObjectItem(partition, "load");
            if ( cJSON_IsNumber(load) ) {
                parts.partitions[parts.num].load = load->valueint;
                printf("Load: %d%%\n", parts.partitions[parts.num].load);
            }
            parts.num++;
        }
    }
    cJSON_Delete(parsedData);
}

int main(int argc, char **argv) {
    assert(argc > 1);

    parse_JSON(argv[1]);

    REAL_TIME = 1;
    if ( argc > 2 ) {
        setenv("LD_PRELOAD", argv[2], 1);
        REAL_TIME = 0;
    }

    if ( !REAL_TIME ) {
        char freq[10];
        sprintf(freq, "%f", parts.freq);
        setenv("TARGET_FREQ", freq, 1);
    }

    create_cgroup();
    for ( size_t i = 0; i < parts.num; i++ ) {
        parts.partitions[i].pid = fork();
        if ( parts.partitions[i].pid == 0 ) {
            kill(getpid(), SIGSTOP);
            if ( execve(parts.partitions[i].path, parts.partitions[i].func, __environ) == -1 ) {
                perror("Error executing application");
                printf("At %s\n", parts.partitions[i].path);
                return -1;
            }
        } else {
            parts.partitions[i].status = STOP;
            add_process_to_cgroup(parts.partitions[i].pid);
        }
    }

    activePartition = 0;

    struct sigaction stop_action = {
        .sa_handler = stop_partition,
        .sa_flags = SA_RESTART
    };

    struct sigaction switch_action = {
        .sa_handler = partition_switch,
        .sa_flags = SA_RESTART
    };

    if ( REAL_TIME ) {
        sigaction(SIGALRM, &switch_action, NULL);
        sigaction(SIGIO, &stop_action, NULL);
    } else {
        sigaction(SIGIO, &switch_action, NULL);
    }

    waitpid(parts.partitions[activePartition].pid, NULL, WUNTRACED);
    cycles_fd = open_cycles_perf_ctr(
        parts.partitions[activePartition].pid, 
        calculate_number_of_cycles(parts.freq, parts.period, parts.partitions[activePartition].load)
    );

    if ( REAL_TIME ) {
        set_partition_timer();
    }
    
    start_cycles_perf_ctr(cycles_fd);
    parts.partitions[activePartition].status = RUNNING;
    kill(parts.partitions[activePartition].pid, SIGCONT);

    while (1) {
        pause();
    }

    return 0;
}
