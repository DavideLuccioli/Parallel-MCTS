#include "mcts.h"
#include "gridworld.h"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <time.h>

#ifdef ENABLE_GPU
#include "cuda_rollout.h"
#endif

// exploration parameter
#define UTC_C 1.414

node *create_node(
    int *gridworld,
    node *parent,
    game_state state,
    action last_action
) {
    node *new = malloc(sizeof(node));

    if (!new) {
        fprintf(stderr, "Error creating node");
        exit(EXIT_FAILURE);
    }

    new->parent = parent;
    for (int i = 0; i < NUM_ACTIONS; i++) {
        new->children[i] = NULL;
    }

    new->state = state;
    new->last_action = last_action;

    new->visits = 0;
    new->total_value = 0;

    int unexplored = 0;
    // add all valid actions for this state to the unexplored array
    if (!state.terminal) {
        for (int i = 0; i < NUM_ACTIONS; i++) {
            action a = (action)i;
            if (valid_move(gridworld, state, a)) {
                new->unexplored_actions[unexplored++] = a;
            }
        }
    }
    new->n_unexplored = unexplored;

    return new;
}

// free the MCTS tree
void mcts_free(node *root) {
    if (!root)
        return;

    for (int i = 0; i < NUM_ACTIONS; i++) {
        mcts_free(root->children[i]);
    }

    free(root);
}

// compute upper confidence bound for trees
static double uct(node *curr, node *child) {
    double win_ratio = child->total_value / child->visits;
    double exploration = sqrt(log(curr->visits) / child->visits);

    return win_ratio + UTC_C * exploration;
}

// find a leaf in the current tree
static node *select_node(node *root) {
    node *curr = root;
    while (true) {
        // if the npde is terminal or has unexplored actions, return it
        if (curr->state.terminal || curr->n_unexplored > 0)
            return curr;

        // otherwise, select the child with the highest UCT score
        node *best_child = NULL;
        double best_score = -DBL_MAX;

        for (int i = 0; i < NUM_ACTIONS; i++) {
            node *child = curr->children[i];
            if (child) {
                double score = uct(curr, child);
                if (score > best_score) {
                    best_score = score;
                    best_child = child;
                }
            }
        }

        assert(best_child != NULL);

        curr = best_child;
    }
}

// add a new child to the node by expanding an unexplored action
// returns the new child
// uses thread-local seed for thread-safe random number generation
static node *expand_node(int *gridworld, node *n, unsigned int *seed) {
    if (n->state.terminal) {
        return n;
    }

    if (n->n_unexplored > 0) {
        // pick a random unexplored action using thread-safe rand_r
        int idx = rand_r(seed) % n->n_unexplored;
        action act = n->unexplored_actions[idx];

        // swap the chosen action with the last unexplored action
        n->unexplored_actions[idx] = n->unexplored_actions[n->n_unexplored - 1];
        n->n_unexplored--;

        // create the new child node
        game_state next_state = step(gridworld, n->state, act);
        node *child = create_node(gridworld, n, next_state, act);

        n->children[act] = child;
        return child;
    }

    // all actions have been explored, return the node itself
    return n;
}

/** perform a rollout (simulation) from the given state
 * @param state the game state to start the rollout from
 * @param max_depth the maximum depth to simulate
 * @param seed pointer to a local seed for thread-safe random number generation
 * @return the reward obtained from the rollout
 **/
double
rollout(int *gridworld, game_state state, int max_depth, unsigned int *seed) {
    int depth = 0;
    game_state curr_state = state;
    action valid_actions[NUM_ACTIONS];

    // Goal position (bottom-right corner)
    const int goal_x = GRID_WIDTH - 1;
    const int goal_y = GRID_HEIGHT - 1;

    // Track the minimum Manhattan distance to goal during rollout
    int start_dist = abs(curr_state.x - goal_x) + abs(curr_state.y - goal_y);
    int min_dist = start_dist;

    while (!curr_state.terminal && depth < max_depth) {
        // gather valid actions for the current state
        int n_valid = 0;
        for (int i = 0; i < NUM_ACTIONS; i++) {
            action a = (action)i;
            if (valid_move(gridworld, curr_state, a)) {
                valid_actions[n_valid++] = a;
            }
        }

        // pick a random valid action and execute it
        // use local seed for thread safety
        action act = valid_actions[rand_r(seed) % n_valid];
        curr_state = step(gridworld, curr_state, act);
        depth++;

        // Update minimum distance to goal
        int dist = abs(curr_state.x - goal_x) + abs(curr_state.y - goal_y);
        if (dist < min_dist) {
            min_dist = dist;
        }
    }

    // If terminal (goal reached), return maximum reward
    if (curr_state.terminal) {
        return 1.0;
    }

    // Otherwise, return a shaped reward based on how close we got to the goal
    int max_dist = (GRID_WIDTH - 1) + (GRID_HEIGHT - 1);
    double reward = (double)(max_dist - min_dist) / max_dist;
    return reward;
}

// backpropagate the result up the tree
// no synchronization needed with root parallelization (each thread has its own
// tree)
static void backpropagate(node *n, double result, int num_rollouts) {
    node *curr = n;
    while (curr) {
        curr->visits += num_rollouts;
        curr->total_value += result;
        curr = curr->parent;
    }
}

void mcts_search(int *gridworld, node *root, int iters, unsigned int seed) {
    int rollout_depth = 100;

#ifndef ENABLE_GPU
    // Arrays to aggregate results from all threads
    // Each thread will contribute its best action's statistics
    double action_total_value[NUM_ACTIONS] = {0};
    int action_total_visits[NUM_ACTIONS] = {0};

#pragma omp parallel
    {
        // create a local seed for each thread
        unsigned int local_seed = seed ^ omp_get_thread_num();
        int num_threads = omp_get_num_threads();
        int iters_per_thread = iters / num_threads;

        // each thread creates its own local tree
        node *local_root = create_node(gridworld, NULL, root->state, -1);

        // run MCTS iterations on local tree (no synchronization needed)
        for (int i = 0; i < iters_per_thread; i++) {
            node *curr = select_node(local_root);
            node *next = expand_node(gridworld, curr, &local_seed);
            double res =
                rollout(gridworld, next->state, rollout_depth, &local_seed);
            backpropagate(next, res, 1);
        }

        // aggregate statistics from local tree into shared arrays
        for (int a = 0; a < NUM_ACTIONS; a++) {
            node *child = local_root->children[a];
            if (child) {
#pragma omp atomic
                action_total_visits[a] += child->visits;
#pragma omp atomic
                action_total_value[a] += child->total_value;
            }
        }

        // free the local tree
        mcts_free(local_root);
    }

    // update the root node with aggregated statistics
    // create children for root with aggregated stats
    for (int a = 0; a < NUM_ACTIONS; a++) {
        if (action_total_visits[a] > 0) {
            // create child node if action was explored
            action act = (action)a;
            if (valid_move(gridworld, root->state, act)) {
                game_state next_state = step(gridworld, root->state, act);
                node *child = create_node(gridworld, root, next_state, act);
                child->visits = action_total_visits[a];
                child->total_value = action_total_value[a];
                root->children[a] = child;
            }
        }
    }
    root->visits = iters;
#else
    int num_rollouts = 256;

    int loops = iters / num_rollouts;
    if (loops < 1) {
        loops = 1;
    }

    for (int i = 0; i < loops; i++) {
        node *curr = select_node(root);
        node *next = expand_node(gridworld, curr, &seed);
        double res = gpu_launch_rollouts(
            next->state.x, next->state.y, num_rollouts, rollout_depth,
            seed + i // use a different seed for each iteration
        );
        backpropagate(next, res, num_rollouts);
    }
    
    root->visits = loops * num_rollouts;

#endif
}

action mcts_best_action(node *root) {
    action best_action = (action)0;
    int most_visits = -1;

    for (int i = 0; i < NUM_ACTIONS; i++) {
        node *child = root->children[i];
        if (child && child->visits > most_visits) {
            most_visits = child->visits;
            best_action = (action)i;
        }
    }

    return best_action;
}
