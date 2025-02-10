# SatSched

Simple scheduler that emulates a multi-tasking single core architecture.
It provides the possibility to configure:

- What is the execution frequency of the system;
- What is the repeting period of executing the set of tasks;
- For each task/partition:
    - What is the id;
    - What is the path of the module to be loaded;
    - What is the command used to execute it;
    - What is the load (percentage of the whole period);


It estimates how much of each task will be executed and repects the time slots allocated.
It makes use of mostly signals and passively wait for signals to minimize overhead.


## Installation

Install satsched with make

```bash
cd satsched
mkdir bin
make
```

A Dockerfile is available to test the scheduler in a virtualized environment (usefull due to creation of cgroup in system files).
To build:

```bash
cd satsched
docker build -t $(tag) .
```

This docker image will use the configuration in ***satsched/configs/arch.json*** as the configuration file.

To run the docker container it's important to give it privileged permissions:

```bash
docker run --privileged -it $(tag)
```
     
## Usage/Examples
Configure the architecture in JSON.

The following example describes a satellite architecture with a execution frequency of *500MHz* and a effective period of *200ms*. There are *4* partitions in total:
```JSON
{
    "system": "Satellite",
    "freq": 500.0,
    "period": 0.2,
    "partitions": [
        {
            "id": 0,
            "function": ["iinit.py"],
            "path": "/usr/bin/iinit.py",
            "load": 70
        },
        {
            "id": 1,
            "function": ["load","load 1"],
            "path": "/usr/bin/load",
            "load": 10
        },
        {
            "id": 2,
            "function": ["load","load 2"],
            "path": "/usr/bin/load",
            "load": 10
        },
        {
            "id": 3,
            "function": ["load","load 3"],
            "path": "/usr/bin/load",
            "load": 10
        }
    ]
}
```

There are two execution modes:
- **Real Time**: In this mode no partition can be run without the real time slot has passed. The emulation frequency should always be at least the emulated frequency in order to respect the number of cycles to be executed. 
- **Emulation Time**: This mode allows for a faster/slower execution of the emulated code in the emulation environment. The emulation is done based on number of cycles and time-dependent tasks (*sleep*, *clock_nanosleep*, *select*) must be modified by the scheduler to account for this change.

In order to execute the scheduler in real-time mode:
```bash
satsched /path/to/config
```

In order to execute in emulation-time mode:
```bash
satsched /path/to/config /path/to/dynamic-lib
```
