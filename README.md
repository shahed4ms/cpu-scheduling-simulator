# CPU Scheduling Simulator

A dependency-free C++17 command-line simulator for comparing classic operating system scheduling policies.

## Features

- First-Come, First-Served (FCFS)
- Non-preemptive Shortest Job First (SJF)
- Preemptive Shortest Remaining Time First (SRTF)
- Round Robin with configurable time quantum
- Timeline including idle CPU intervals
- Completion, turnaround, waiting and response times for every process
- Validation of malformed process rows and invalid scheduling inputs

This is an educational simulation of a single CPU, not an operating system scheduler. Arrival and burst times are integer time units. Ties preserve arrival/input order. SRTF reconsiders scheduling on each arrival and completion, preempting a running process when a shorter remaining job is ready. Round Robin queues new arrivals before requeuing the interrupted job.

## Build and run

With a C++17 compiler:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -pedantic main.cpp -o cpu-scheduler
./cpu-scheduler fcfs < example.txt
./cpu-scheduler sjf < example.txt
./cpu-scheduler srtf < example.txt
./cpu-scheduler rr 2 < example.txt
```

Input consists of one process per line: `ID arrival burst`. Blank lines and lines beginning with `#` are ignored. Burst times and the Round Robin quantum must be positive. Process IDs must be unique.

## Test

```sh
g++ -std=c++17 -O2 -Wall -Wextra -pedantic tests.cpp -o scheduler-tests
./scheduler-tests
```

Or use CMake:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests cover known execution sequences, ties, idle time, invalid inputs, and randomized schedules. Randomized checks validate burst conservation, arrival constraints, timeline continuity, and computed metrics across all four policies. SRTF is also compared against a simple independent time-unit reference scheduler for randomized inputs.

## Metrics

- **Turnaround:** completion minus arrival.
- **Waiting:** turnaround minus burst.
- **Response:** first CPU start minus arrival.
