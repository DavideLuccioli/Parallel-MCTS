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
} node;

// create a new node
node *create_node(
    int *gridworld,
    node *parent,
    game_state state,
    action last_action
);

// free the MCTS tree
void mcts_free(node *root);

void mcts_search(int *gridworld, node *root, int iters, unsigned int seed);

action mcts_best_action(node *root);

#endif
