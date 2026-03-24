// CPU scheduling simulation: FCFS, preemptive SJF, and Round Robin.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef enum {
    ALG_FCFS = 1,
    ALG_SJF = 2,
    ALG_RR = 3
} Algorithm;

/* Process structure to hold all relevant information about a process.*/
typedef struct {
    int pid; //pid = arrival time
    int arrival;
    int remaining; // remaining burst time
    int wait; // total waiting time accumulated 
    int turnaround; // total turnaround time accumulated
} Process;

/* Comparison function for sorting processes by PID */
static int cmp_pid(const void *a, const void *b)
{
    const Process *pa = (const Process *)a;
    const Process *pb = (const Process *)b;

    if (pa->pid < pb->pid) return -1;
    if (pa->pid > pb->pid) return 1;
    return 0;
}

/* FCFS algorithm */
/* Select the next process to run for FCFS. */
/* Returns the index of the process, or -1 if none are ready. */
static int select_fcfs(Process *p, int n, int t)
{
    int best = -1;
    int bestArrival = INT_MAX;

    for (int i = 0; i < n; i++) {
        // skip process that has completed
        if (p[i].remaining <= 0)
            continue;
        // skip process that has not arrived yet
        if (p[i].arrival > t)
            continue;
        // select process with earliest arrival time, tie-break by PID
        if (p[i].arrival < bestArrival){
            bestArrival = p[i].arrival;
            best = i;
        }
    }

    return best;
}

/* SJF preemptive algorithm */
/* Select the process with the shortest remaining burst time */
static int select_sjf_preemptive(Process *p, int n, int t, int current)
{
    // find the minimum remaining burst time among ready processes
    int minRem = INT_MAX;
    for (int i = 0; i < n; i++) {
        if (p[i].remaining <= 0)
            continue;
        if (p[i].arrival > t)
            continue;
        if (p[i].remaining < minRem)
            minRem = p[i].remaining;
    }

    // if no ready processes, return -1
    if (minRem == INT_MAX)
        return -1;

    // tie goes to the currently running process
    if (current >= 0 && p[current].remaining > 0 && p[current].arrival <= t && p[current].remaining == minRem)
        return current;

    // if tie among multiple ready processes, select the one with smallest PID
    int best = -1;
    for (int i = 0; i < n; i++) {
        if (p[i].remaining <= 0)
            continue;
        if (p[i].arrival > t)
            continue;
        if (p[i].remaining == minRem) {
            if (best < 0 || p[i].pid < p[best].pid)
                best = i;
        }
    }

    return best;
}

/* If no process is ready, return the arrival time of the next process */
static int next_arrival_time(Process *p, int n, int t)
{
    int nextT = INT_MAX;

    for (int i = 0; i < n; i++) {
        if (p[i].remaining <= 0)
            continue;
        if (p[i].arrival > t && p[i].arrival < nextT)
            nextT = p[i].arrival;
    }

    return nextT;
}

/* FCFS implementations (each produces per-tick output and updates procs[]). */
static void run_fcfs(Process *procs, int n)
{
    printf("First Come First Served\n");

    int completed = 0;
    int t = 0;
    int active = -1;

    while (completed < n) {
        if (active >= 0 && procs[active].remaining <= 0)
            active = -1;

        // if no active process, select the next one using FCFS
        if (active < 0) {
            active = select_fcfs(procs, n, t);
            if (active < 0) {
                int nextT = next_arrival_time(procs, n, t);
                if (nextT == INT_MAX)
                    break;
                t = nextT;
                continue;
            }
        }

        printf("T%d : P%d - Burst left %d, Wait time %d, Turnaround time %d\n",
               t, procs[active].pid, procs[active].remaining, procs[active].wait, procs[active].turnaround);

        // update wait and turnaround time for all ready processes
        for (int i = 0; i < n; i++) {
            if (procs[i].remaining <= 0) continue;
            if (procs[i].arrival > t) continue;
            procs[i].turnaround += 1;
            if (i != active) procs[i].wait += 1;
        }

        procs[active].remaining -= 1;
        if (procs[active].remaining == 0) {
            completed++;
            active = -1;
        }

        t++;
    }
}

/* SJF implementations (always selects the shortest job) */
static void run_sjf(Process *procs, int n)
{
    printf("Shortest Job First\n");

    int completed = 0;
    int t = 0;
    int active = -1;

    while (completed < n) {
        if (active >= 0 && procs[active].remaining <= 0)
            active = -1;

        // select the process with the shortest remaining burst time
        int best = select_sjf_preemptive(procs, n, t, active);
        if (best < 0) {
            int nextT = next_arrival_time(procs, n, t);
            if (nextT == INT_MAX) break;
            t = nextT;
            continue;
        }
        active = best;

        printf("T%d : P%d  - Burst left %3d, Wait time %3d, Turnaround time %3d\n",
               t, procs[active].pid, procs[active].remaining, procs[active].wait, procs[active].turnaround);

        // update wait and turnaround time for all ready processes
        for (int i = 0; i < n; i++) {
            if (procs[i].remaining <= 0) continue;
            if (procs[i].arrival > t) continue;
            procs[i].turnaround += 1;
            if (i != active) procs[i].wait += 1;
        }

        // run the active process for one tick
        procs[active].remaining -= 1;
        if (procs[active].remaining == 0) {
            completed++;
            active = -1;
        }

        t++;
    }
}

/* RR implementations (each process is selected in circular order)
   Sample from https://github.com/waduhek/Process-Scheduling-Algorithms/blob/master/Round-Robin.c */
static void run_rr(Process *procs, int n, int quantum)
{
    printf("Round Robin with Quantum %d\n", quantum);

    int completed = 0;
    int t = 0;
    int active = -1;
    int quantumLeft = 0;
    int rr_idx = 0;

    while (completed < n) {
        if (active < 0) {
            int found = -1;
            for (int k = 0; k < n; k++) {
                int i = (rr_idx + k) % n;
                if (procs[i].remaining > 0 && procs[i].arrival <= t) { found = i; break; }
            }
            if (found < 0) {
                int nextT = next_arrival_time(procs, n, t);
                if (nextT == INT_MAX) break;
                t = nextT; continue;
            }
            active = found;
            quantumLeft = (procs[active].remaining < quantum) ? procs[active].remaining : quantum;
        }

        printf("T%d : P%d  - Burst left %3d, Wait time %3d, Turnaround time %3d\n",
               t, procs[active].pid, procs[active].remaining, procs[active].wait, procs[active].turnaround);

        for (int i = 0; i < n; i++) {
            if (procs[i].remaining <= 0) continue;
            if (procs[i].arrival > t) continue;
            procs[i].turnaround += 1;
            if (i != active) procs[i].wait += 1;
        }

        procs[active].remaining -= 1;
        if (procs[active].remaining == 0) {
            completed++;
            quantumLeft = 0;
            rr_idx = (active + 1) % n;
            active = -1;
        } else {
            quantumLeft -= 1;
            if (quantumLeft == 0) { rr_idx = (active + 1) % n; active = -1; }
        }

        t++;
    }
}

/* Entry point for simulation */
/* It calls the selected algo and prints the results */
static void simulate(Process *procs, int n, Algorithm alg, int quantum)
{
    if (alg == ALG_FCFS) run_fcfs(procs, n);
    else if (alg == ALG_SJF) run_sjf(procs, n);
    else run_rr(procs, n, quantum);

    /* final statistics and per-process printout */
    double sumWait = 0.0;
    double sumTurn = 0.0;

    for (int i = 0; i < n; i++) {
        sumWait += procs[i].wait;
        sumTurn += procs[i].turnaround;
    }

    // calculate avg wait and turnaround time
    double avgWait = sumWait / (double)n;
    double avgTurn = sumTurn / (double)n;

    // print per-process statistics:
    for (int i = 0; i < n; i++) {
        printf("\nP%d\n", procs[i].pid);
        printf("        Waiting time: %12d\n", procs[i].wait);
        printf("        Turnaround time: %12d\n", procs[i].turnaround);
    }

    printf("\nTotal average waiting time:     %.1f\n", avgWait);
    printf("Total average turnaround time:  %.1f\n", avgTurn);
}

/* Read input and invoke simulation */
int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "Error: invalid arguments.\n");
        exit(1);
    }

    Algorithm alg;
    int quantum = 0;
    const char *filename = NULL;

    if (strcmp(argv[1], "-f") == 0 && argc == 3) { //2 param
        alg = ALG_FCFS;
        filename = argv[2];
    } else if (strcmp(argv[1], "-s") == 0 && argc == 3) { //2 param
        alg = ALG_SJF;
        filename = argv[2];
    } else if (strcmp(argv[1], "-r") == 0 && argc == 4) { //3 param
        alg = ALG_RR;
        char *endptr = NULL;
        quantum = (int)strtol(argv[2], &endptr, 10);
        // validate quantum
        if (endptr == argv[2] || *endptr != '\0' || quantum <= 0) {
            fprintf(stderr, "Error: invalid quantum '%s'.\n", argv[2]);
            return 1;
        }
        // read last param as filename
        filename = argv[3];
    } else if (strcmp(argv[1], "-f") == 0 || strcmp(argv[1], "-s") == 0 || strcmp(argv[1], "-r") == 0) {
        fprintf(stderr, "Error: invalid option.\n");
        return 1;
    }

    // read input file, if cannot open, print file cannot be opened
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: cannot open input file '%s'.\n", filename);
        exit(1);
    }

    Process procs[200]; // use array to store processes
    int n = 0; // already read
    
    // read file line by line
    while (1) {
        int pid = -1;
        int burst = -1;
        int rc = fscanf(fp, " P%d , %d", &pid, &burst); // read line as https://www.geeksforgeeks.org/c/scanf-and-fscanf-in-c/

        // if at end of file, break
        if (rc == EOF)
            break;
        
        // if not 2 items read, print error and exit
        if (rc != 2) {
            fprintf(stderr, "Error: malformed input line in file '%s'.\n", filename);
            fclose(fp);
            return 1;
        }

        // validate pid and burst
        if (pid < 0 ) {
            fprintf(stderr, "Error: invalid pid %d in input.\n", pid);
            fclose(fp);
            return 1;
        }
        if (burst <= 0) {
            fprintf(stderr, "Error: invalid burst %d for P%d (must be > 0).\n", burst, pid);
            fclose(fp);
            return 1;
        }

        // if too many processes, print error and exit
        if (n >= (int)(sizeof(procs) / sizeof(procs[0]))) {
                    fprintf(stderr, "Error: too many processes in input.\n");
                    fclose(fp);
                    return 1;
        }
        procs[n].pid = pid;
        procs[n].arrival = pid; // arrival time = pid
        procs[n].remaining = burst;
        procs[n].wait = 0;
        procs[n].turnaround = 0;
        n++;
    }

    fclose(fp);

    if (n <= 0) {
        fprintf(stderr, "Error: input contained no processes.\n");
        return 1;
    }

    qsort(procs, n, sizeof(Process), cmp_pid);

    simulate(procs, n, alg, quantum);

    return 0;
}

