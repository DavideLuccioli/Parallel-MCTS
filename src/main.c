#if _XOPEN_SOURCE < 600
#define _XOPEN_SOURCE 600
#endif

#include "hpc.h"

#include "gridworld.h"
#include "mcts.h"
#include <time.h>

#define MAX_STEPS 100
#define MAX_DEPTH 100000
#define BENCHMARK_STEPS 130 // Fixed steps for fair benchmarking

int main(int argc, char *argv[]) {
    // Setup Logging
    FILE *log_file = fopen("logs/game_trace.csv", "w");
    if (!log_file) {
        fprintf(stderr, "Failed to open log file");
        return 1;
    }
    fprintf(log_file, "Step,X,Y,Visits,BestAction,WinRate\n");

    init_grid(42, 0.2);
    game_state current_state = start_state();

    draw_grid(current_state);

    int steps = 0;
    printf(
        "Starting game loop (%d fixed steps for benchmarking)...\n",
        BENCHMARK_STEPS
    );
    double start = hpc_gettime();
    int steps_to_goal = 0;

    // Run fixed number of steps for fair performance comparison
    while (steps < BENCHMARK_STEPS) {

        // Create root node for MCTS
        node *root = create_node(NULL, current_state, -1);

        // Run MCTS to get the best action
        mcts_search(root, MAX_DEPTH, steps);
        action best_action = mcts_best_action(root);

        /*         // Log current step
                node *best_child = root->children[best_action];
                double win_rate =
                    best_child ? (best_child->total_value / best_child->visits)
           * 100.0 : 0.0; fprintf( log_file, "%d,%d,%d,%d,%d,%.2f\n", steps,
           current_state.x, current_state.y, root->visits, best_action, win_rate
                );
         */
        // Execute the best action (reset if terminal to continue benchmarking)
        current_state = step(current_state, best_action);
        steps++;
        if (current_state.terminal) {
            steps_to_goal = steps;
            current_state = start_state(); // Reset to continue benchmark
        }
        mcts_free(root);
        /*       printf(
                  "Step %d: Current Position (%d, %d)\n", steps,
           current_state.x, current_state.y
              ); */

        // draw_grid(current_state);
    }
    double end = hpc_gettime();
    if (steps_to_goal > 0) {
        printf("Reached goal in %d steps during benchmark.\n", steps_to_goal);
    } else {
        printf("Did not reach goal in %d benchmark steps.\n", BENCHMARK_STEPS);
    }
    printf(
        "Benchmark finished: %d steps in %.2f seconds (%.4f sec/step).\n",
        steps, end - start, (end - start) / steps
    );

    fclose(log_file);
    return 0;
}
