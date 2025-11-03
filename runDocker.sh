#!/bin/sh

docker run --cpuset-cpus=$1 -it --privileged --log-driver=none --network none -v /tmp/satsched:/tmp/satsched test

