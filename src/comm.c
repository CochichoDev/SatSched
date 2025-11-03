#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "comm.h"
#include "state.h"

static int sockfd;

int recv_core_num() {
    struct cpu_packet request = {.req = 1, .type = TYPE_CPU};
    struct comm_packet packet;
    struct sockaddr_un client;
    socklen_t client_len;

    gethostname(request.hash, 12);
    request.hash[12] = 0;

    /* Send the request to server */
    clock_gettime(CLOCK_MONOTONIC, &request.timestamp);
    if ( sendto(sockfd, &request, sizeof(request), 0, (const struct sockaddr *)&server, sizeof(server)) < 0 ) {
        perror("Error sending cpu request packet");
    }

    if ( recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *) &client, &client_len) < 0 ) {
        perror("Error receiving core number info");
        return -1;
    }

    return ( (struct cpu_packet *)&packet)->core_num;
}

void send_log_packet(size_t prev, size_t next) {
    struct timespec monotonic_time;
    struct timespec cpu_time;
    clock_gettime(CLOCK_MONOTONIC, &monotonic_time);
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &cpu_time);
    //printf("Cycles: %lu at time %lus %lums\n", packet.cycles, packet.timestamp.tv_sec, packet.timestamp.tv_nsec);

    ReadResult pid_result = read_pid_cycles();

    struct rtdata_packet packet = {
        .type = TYPE_RTDATA,
        .id_prev = prev,
        .id_next = next,
        .inactive_time = pid_result.time_enable - pid_result.time_running,
        .cycles = pid_result.value
    };

    ReadResult result = read_core_cycles();

    packet.timestamp = monotonic_time;
    packet.measurement_period = ( (monotonic_time.tv_sec - full_time.tv_sec) * 1e6 ) + \
     ( (monotonic_time.tv_nsec - full_time.tv_nsec) / 1e3 );
    packet.active_period = ( (cpu_time.tv_sec - active_time.tv_sec) * 1e6 ) + \
     ( (cpu_time.tv_nsec - active_time.tv_nsec) / 1e3 );

    packet.cycles_est = (uint64_t) (( ( (double) result.value ) / packet.measurement_period ) * packet.active_period);

    if ( sendto(sockfd, &packet, sizeof(packet), 0, (const struct sockaddr *)&server, sizeof(server)) < 0 ) {
        perror("Error sending log packet");
    }
    full_time = monotonic_time;
    active_time = cpu_time;
}

int create_bind_socket(char *id) {
    sockfd = socket(AF_UNIX, SOCK_DGRAM, 0);

    struct sockaddr_un addr = {
        .sun_family = AF_UNIX
    };
    strncpy(addr.sun_path, id, strlen(id));

    if ( bind(sockfd, (const struct sockaddr *)&addr, sizeof(addr)) ) {
        perror("Error binding the socket");
        exit(1);
    }
    chmod(id, S_IRWXO);
    return sockfd;
}
