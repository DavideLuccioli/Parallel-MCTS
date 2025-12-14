#ifndef MCTS_H
#define MCTS_H

#include "gridworld.h"
#include <omp.h>
#include <stdlib.h>

typedef struct node {
    struct node *parent;
    struct node *children[NUM_ACTIONS];

    game_state state;
    action last_action;

    int visits;
    // accumulated reward
    double total_value;

    action unexplored_actions[NUM_ACTIONS];
    int n_unexplored;

    // concurrency lock
    omp_lock_t lock;
} node;

// create a new node
node *create_node(node *parent, game_state state, action last_action);

// free the MCTS tree
void mcts_free(node *root);

void mcts_search(node *root, int iters);

action mcts_best_action(node *root);

#endif
