#ifndef GPU_ROLLOUT_H
#define GPU_ROLLOUT_H

#include <stdint.h>

void gpu_init(int *host_map, int width, int height);

void gpu_cleanup();

/**
 * Run parallel rollouts on the GPU for a single state.
 * * @param start_x       Agent X position
 * @param start_y       Agent Y position
 * @param num_rollouts  How many simulations to run
 * @param max_depth     Max steps per simulation
 * @param seed          Random seed
 * @return              The average reward (0.0 to 1.0)
 */
double gpu_launch_rollouts(
    int start_x,
    int start_y,
    int num_rollouts,
    int max_depth,
    unsigned int seed
);

#endif