Simple schedular that emulates a multi-tasking single core architecture.

It provides the possibility to configure:
    - What is the execution frequency of the system;
    - What is the repeting period of executing the set of tasks;
    - For each task/partition:
        - What is the id;
        - What is the name of the module to be loaded;
        - What is the load (percentage of the whole period);

It estimates how much of each task will be executed and repects the time slots allocated.
It makes use of mostly signals and passively wait for signals to minimize overhead.
