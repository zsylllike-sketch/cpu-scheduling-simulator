# CPU Scheduling Simulator

This repository contains a small C program that simulates CPU scheduling algorithms (FCFS, preemptive SJF, and Round Robin) and prints a per-tick trace and final statistics.

## Files

- `assignment -4.c`  — main C source implementing the simulator.
- `assignment-4-input.csv` — sample input CSV (one process per line).
- `assignment4` — compiled binary (created by the build step below).

## Build

Compile with GCC (C11) and enable common warnings:

```bash
gcc -Wall -Wextra -std=c11 -o assignment4 "assignment -4.c"
```

## Usage

The program accepts one of three modes and a filename (for RR, supply a quantum):

- First-Come-First-Served (non-preemptive):

```bash
./assignment4 -f assignment-4-input.csv
```

- Shortest-Job-First (preemptive by remaining burst):

```bash
./assignment4 -s assignment-4-input.csv
```

- Round-Robin with quantum (positive integer):

```bash
./assignment4 -r 4 assignment-4-input.csv
```

If arguments are missing or invalid, the program prints a usage message to stderr and exits with a non-zero status.

## Input format

Each input line must have the following strict format (spaces around tokens are tolerated):

P<id>,<burst>

- `P` followed by an integer process id (unique, non-negative)
- A comma `,`
- A positive integer burst length (CPU time required)

Example lines:

```
P0,3
P1,8
P2,1
```

The program validates for duplicate PIDs and malformed lines.

## Output

- Per-tick trace: one line per time unit showing the tick number, which process ran, that process's remaining burst, and current wait/turnaround times. Example:

```
T0 : P0 - Burst left 3, Wait time 0, Turnaround time 0
```

- Final per-process stats: printed as two lines per process, numbers aligned in the same column, followed by overall average waiting and turnaround times printed with one decimal place.

## Notes

- Quantum for RR must be a positive integer.
- The simulator uses a simple array-rotation RR implementation (no dynamic queue growth).
- The code is intended to be minimal and easy to read; each logical statement is kept to its own line where reasonable.

## Next steps / optional helpers

If you'd like, I can add a `run_tests.sh` script to run the three algorithms and save logs (e.g., `output-fcfs.txt`, `output-sjf.txt`, `output-rr.txt`). I can also add a small sample `assignment-4-input.csv` if you want a different test set.

---

If anything in this README should be changed (formatting, extra examples, or license), tell me and I'll update it.
