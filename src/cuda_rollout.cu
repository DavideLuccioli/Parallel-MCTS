#if _XOPEN_SOURCE < 600
#define _XOPEN_SOURCE 600
#endif

#include "hpc.h"
#include <curand_kernel.h>
#include <stdio.h>
#include <stdlib.h>

// These live on the GPU memory
static int *dev_map = NULL;
static int grid_width = 0;
static int grid_height = 0;

// Temporary buffers for reduction
static float *dev_results = NULL;
static size_t max_rollouts = 0;

__device__ bool is_valid(int x, int y, int w, int h, const int *grid) {
    if (x < 0 || x >= w || y < 0 || y >= h)
        return false;

    if (grid[y * w + x] == 1)
        return false;
    return true;
}

__global__ void rollout_kernel(
    int start_x,
    int start_y,
    int w,
    int h,
    int *grid,
    float *results,
    int n_rollouts,
    int max_depth,
    unsigned int seed
) {

    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= n_rollouts)
        return;

    curandState state;
    // use different seed for each thread
    curand_init(seed + idx, idx, 0, &state);

    // 2. Setup Simulation
    int x = start_x;
    int y = start_y;
    int goal_x = w - 1;
    int goal_y = h - 1;

    // Heuristic tracking
    int min_dist = abs(x - goal_x) + abs(y - goal_y);

    for (int step = 0; step < max_depth; step++) {
        if (x == goal_x && y == goal_y) {
            min_dist = 0;
            break;
        }

        // Gather valid moves
        int moves[4];
        int count = 0;

        if (is_valid(x, y - 1, w, h, grid))
            moves[count++] = 0;
        if (is_valid(x, y + 1, w, h, grid))
            moves[count++] = 1;
        if (is_valid(x - 1, y, w, h, grid))
            moves[count++] = 2;
        if (is_valid(x + 1, y, w, h, grid))
            moves[count++] = 3;

        if (count == 0)
            break;

        // Pick one
        int pick = moves[curand(&state) % count];

        if (pick == 0)
            y--;
        else if (pick == 1)
            y++;
        else if (pick == 2)
            x--;
        else if (pick == 3)
            x++;

        // Update hieuristic
        int dist = abs(x - goal_x) + abs(y - goal_y);
        if (dist < min_dist)
            min_dist = dist;
    }

    float max_dist = (float)(w + h);
    float score = 1.0f - ((float)min_dist / max_dist);
    if (score < 0.0f)
        score = 0.0f;

    results[idx] = score;
}

extern "C" void gpu_init(int *host_map, int w, int h) {
    grid_width = w;
    grid_height = h;
    size_t map_size = w * h * sizeof(int);

    // Allocate and Copy Map ONCE
    cudaSafeCall(cudaMalloc(&dev_map, map_size));
    cudaSafeCall(
        cudaMemcpy(dev_map, host_map, map_size, cudaMemcpyHostToDevice)
    );

    max_rollouts = 4096;
    
    cudaSafeCall(cudaMalloc(&dev_results, max_rollouts * sizeof(float)));
}

extern "C" void gpu_cleanup() {
    if (dev_map)
        cudaFree(dev_map);
    if (dev_results)
        cudaFree(dev_results);
}

extern "C" double gpu_launch_rollouts(
    int start_x,
    int start_y,
    int num_rollouts,
    int max_depth,
    unsigned int seed
) {
    if (num_rollouts > (int)max_rollouts) {
        fprintf(
            stderr, "Error: Requested %d rollouts, max is %zu\n", num_rollouts,
            max_rollouts
        );
        return 0.0;
    }

    int threads = 256;
    int blocks = (num_rollouts + threads - 1) / threads;

    rollout_kernel<<<blocks, threads>>>(
        start_x, start_y, grid_width, grid_height, dev_map, dev_results,
        num_rollouts, max_depth, seed
    );

    cudaSafeCall(cudaGetLastError());

    float *host_results = (float *)malloc(num_rollouts * sizeof(float));
    cudaSafeCall(cudaMemcpy(
        host_results, dev_results, num_rollouts * sizeof(float),
        cudaMemcpyDeviceToHost
    ));

    // accumulate results
    double total_score = 0.0;
    for (int i = 0; i < num_rollouts; i++) {
        total_score += host_results[i];
    }

    free(host_results);
    return total_score;
}