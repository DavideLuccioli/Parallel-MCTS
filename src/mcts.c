#include "mcts.h"
#include "gridworld.h"
#include <assert.h>
#include <float.h>
#include <math.h>

#define UTC_C 1.414 // exploration parameter

node *create_node(node *parent, game_state state, action last_action) {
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
            if (valid_move(state, a)) {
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
double uct(node *curr, node *child) {
    double win_ratio = child->total_value / child->visits;
    double exploration = sqrt(log(curr->visits) / child->visits);

    return win_ratio + UTC_C * exploration;
}

// find a leaf in the current tree
node *select_node(node *root) {
    node *curr = root;
    while (true) {
        if (curr->state.terminal || curr->n_unexplored > 0)
            return curr;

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

    return curr;
}

// add a new child to the node by expanding an unexplored action
// returns the new child
node *expand_node(node *n) {
    if (n->n_unexplored == 0 || n->state.terminal) {
        return n;
    }

    // pick a random unexplored action
    int idx = rand() % n->n_unexplored;
    action act = n->unexplored_actions[idx];

    // swap the chosen action with the last unexplored action
    n->unexplored_actions[idx] = n->unexplored_actions[n->n_unexplored - 1];
    n->n_unexplored--;

    // create the new child node
    game_state next_state = step(n->state, act);
    node *child = create_node(n, next_state, act);

    n->children[act] = child;
    return child;
}

// perform a random rollout from the given node state
double rollout(game_state state, int max_depth) {
    int depth = 0;
    game_state curr_state = state;

    while (!curr_state.terminal && depth < max_depth) {
        // gather valid actions for the current state
        action valid_actions[NUM_ACTIONS];
        int n_valid = 0;
        for (int i = 0; i < NUM_ACTIONS; i++) {
            action a = (action)i;
            if (valid_move(curr_state, a)) {
                valid_actions[n_valid++] = a;
            }
        }

        // pick a random valid action and execute it
        action act = valid_actions[rand() % n_valid];
        curr_state = step(curr_state, act);
        depth++;
    }

    if (curr_state.terminal) {
        return 1.0;
    }
    else {
        return 0.0;
    }
}

void backpropagate(node *n, double result) {
    node *curr = n;
    while (curr) {
        curr->visits++;
        curr->total_value += result;
        curr = curr->parent;
    }
}

void mcts_search(node *root, int iters) {
    for (int i = 0; i < iters; i++) {
        node *curr = select_node(root);

        node *next = expand_node(curr);

        double res = rollout(next->state, 100);

        backpropagate(next, res);
    }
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
