#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <errno.h>
#include <time.h>

#define NR_set_scheduling_params 341
#define NR_get_scheduling_params 342
#define NR_get_scheduling_score 343

struct d_params {
    long deadline_1;
    long deadline_2;
    long computation_time;
};

void run_process(struct d_params params) {
    syscall(NR_set_scheduling_params, params.deadline_1, params.deadline_2, params.computation_time);
    long start_time = time(NULL);

    // Εκτέλεση διεργασίας για χρόνο `computation_time`
    while (time(NULL) - start_time < params.computation_time / 1000) {
        // Simulate some work
    }

    printf("Process %d finished at time %ld\n", getpid(), time(NULL));
}

int main() {
    struct d_params params1 = {5, 10, 2000};
    struct d_params params2 = {8, 15, 3000};
    struct d_params params3 = {2, 7, 1000};

    if (fork() == 0) {
        run_process(params1);
        return 0;
    }
    if (fork() == 0) {
        run_process(params2);
        return 0;
    }
    if (fork() == 0) {
        run_process(params3);
        return 0;
    }

    sleep(20); // Allow processes to run
    return 0;
}
