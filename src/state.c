#include <sys/un.h>
#include <sys/socket.h>

#include "types.h"

int CORE = -1;

int REAL_TIME = 0;

struct sockaddr_un server = {
    .sun_family = AF_UNIX,
    .sun_path = "/tmp/satsched/manager"
};

struct timespec full_time, active_time;
