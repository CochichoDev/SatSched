#pragma once

#include <sys/un.h>

#include "types.h"


extern int CORE;
extern int REAL_TIME;
extern struct sockaddr_un server;
extern struct timespec full_time, active_time;
