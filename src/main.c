#include <assert.h>
#include <bits/time.h>
#include <bits/types/sigset_t.h>
#include <bits/types/struct_timeval.h>
#include <dlfcn.h>
#include <signal.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "cJSON.h"
#include "perf.h"
#include "state.h"

#define TRUE 1
#define FALSE 0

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

void partition_switch(int sig) {
    stop_cycles_perf_ctr(cycles_fd);
    kill(parts.partitions[activePartition].pid, SIGSTOP);
    activePartition = (activePartition + 1) % parts.num;

    struct read_result result;
    read(cycles_fd, &result, sizeof(struct read_result));
    printf("Number of cycles counted: %lu\n", result.value);
    close(cycles_fd);
    cycles_fd = open_cycles_perf_ctr(
        parts.partitions[activePartition].pid, 
        calculate_number_of_cycles(parts.freq, parts.period, parts.partitions[activePartition].load)
    );

    sigset_t wait_set;
    sigemptyset(&wait_set);
    sigaddset(&wait_set, SIGALRM);

    int received_signal;
    sigwait(&wait_set, &received_signal);

    set_partition_timer();
    start_cycles_perf_ctr(cycles_fd);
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

    for ( size_t i = 0; i < parts.num; i++ ) {
        parts.partitions[i].pid = fork();
        if ( parts.partitions[i].pid == 0 ) {
            kill(getpid(), SIGSTOP);
            if ( execv(parts.partitions[i].path, parts.partitions[i].func) == -1 ) {
                perror("Error executing application");
                printf("At %s\n", parts.partitions[i].path);
                return -1;
            }
        } else {
            printf("Launched the partition: %ld\n", i);
        }
    }

    activePartition = 0;

    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGALRM);
    sigprocmask(SIG_BLOCK, &mask, NULL);

    struct sigaction switch_action = {
        .sa_handler = partition_switch,
        .sa_flags = SA_RESTART
    };

    sigaction(SIGIO, &switch_action, NULL);

    cycles_fd = open_cycles_perf_ctr(
        parts.partitions[activePartition].pid, 
        calculate_number_of_cycles(parts.freq, parts.period, parts.partitions[activePartition].load)
    );

    set_partition_timer();
    
    start_cycles_perf_ctr(cycles_fd);
    kill(parts.partitions[activePartition].pid, SIGCONT);

    while (1) {
        pause();
    }

    return 0;
}
