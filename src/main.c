#if _XOPEN_SOURCE < 600
#define _XOPEN_SOURCE 600
#endif

#include "hpc.h"

#include "gridworld.h"
#include "mcts.h"

#include "cuda_rollout.h"

#include <time.h>

#define MAX_STEPS 130
#define MAX_DEPTH 100000

int main(int argc, char *argv[]) {

    unsigned int master_seed = 36;
    if (argc > 1) {
        master_seed = (unsigned int)atoi(argv[1]);
    }
    #ifdef ENABLE_GPU
    extern int num_rollouts;
    if (argc > 2) {
        num_rollouts = atoi(argv[2]);
    }
    #endif

    // initialize gridworld
    int grid[GRID_WIDTH * GRID_HEIGHT];
    size_t grid_size = GRID_WIDTH * GRID_HEIGHT * sizeof(int);

    float obstacle_prob = 0.2;

    init_grid(grid, grid_size, master_seed, obstacle_prob);

#ifdef ENABLE_GPU
    gpu_init(grid, GRID_WIDTH, GRID_HEIGHT);
#endif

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

        mcts_free(root);

        // Execute the best action
        current_state = step(grid, current_state, best_action);
        steps++;

        // reset if terminal to continue benchmark
        if (current_state.terminal) {
            steps_to_goal = steps;
            current_state = start_state();
        }
    }

    double end = hpc_gettime();

    int success = steps_to_goal > 0 ? 1 : 0;

    int threads;

#ifdef ENABLE_GPU
    threads = num_rollouts;
#else
    threads = omp_get_max_threads();
#endif

    printf(
        "%u,%d,%.2f,%d,%d\n", master_seed, threads, end - start, steps_to_goal,
        success
    );

    return 0;
}
