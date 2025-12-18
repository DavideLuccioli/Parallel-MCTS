#if _XOPEN_SOURCE < 600
#define _XOPEN_SOURCE 600
#endif

#include "hpc.h"

#include "gridworld.h"
#include "mcts.h"
#include <time.h>

#define MAX_STEPS 130
#define MAX_DEPTH 100000

int main(int argc, char *argv[]) {
    // Setup Logging
    bool logging = false;
#ifdef LOGGING
    logging = true;
#endif

    FILE *log_file = fopen("logs/game_trace.csv", "w");
    if (logging) {
        if (!log_file) {
            fprintf(stderr, "Failed to open log file");
            return 1;
        }

        fprintf(log_file, "Step,X,Y,Visits,BestAction,WinRate\n");
    }

    unsigned int master_seed = 420;
    if (argc > 1) {
        master_seed = (unsigned int)atoi(argv[1]);
    }

    // initialize gridworld
    int grid[GRID_WIDTH * GRID_HEIGHT];
    size_t grid_size = GRID_WIDTH * GRID_HEIGHT * sizeof(int);

    float obstacle_prob = 0.2;

    init_grid(grid, grid_size, master_seed, obstacle_prob);
    game_state current_state = start_state();

    int steps = 0;
    int steps_to_goal = 0;
    double start = hpc_gettime();
	
    // Run fixed number of steps for fair performance comparison
    while (steps < MAX_STEPS) {
		
        // Create root node for MCTS
        node *root = create_node(grid, NULL, current_state, -1);

        // Run MCTS to get the best action
        // change seed per step to ensure different simulations
        mcts_search(grid, root, MAX_DEPTH, master_seed + steps);
        action best_action = mcts_best_action(root);

        if (logging) {
            // Log current step
            node *best_child = root->children[best_action];
            double win_rate =
                best_child
                    ? (best_child->total_value / best_child->visits) * 100.0
                    : 0.0;
            fprintf(
                log_file, "%d,%d,%d,%d,%d,%.2f\n", steps, current_state.x,
                current_state.y, root->visits, best_action, win_rate
            );
        }

        // Execute the best action (reset if terminal to continue
        // benchmarking)
        current_state = step(grid, current_state, best_action);
        steps++;
        if (current_state.terminal) {
            steps_to_goal = steps;
            current_state = start_state(); // Reset to continue benchmark
        }
        mcts_free(root);
    }
    double end = hpc_gettime();

    int success = steps_to_goal > 0 ? 1 : 0;

    printf(
        "%u,%d,%.2f,%d,%d\n", master_seed, omp_get_max_threads(), end - start,
        steps_to_goal, success
    );

    // cleanup output files
    if (logging)
        fclose(log_file);

    return 0;
}
