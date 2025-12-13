#include "gridworld.h"
#include "mcts.h"

int main(int argc, char *argv[]) {
    printf("Testing MCTS...\n");
    init_grid();

    // 1. Create Root
    game_state root_state = start_state();
    node *root = create_node(NULL, root_state, (action)-1);

    printf("Root created. Unexpanded actions: %d\n", root->n_unexplored);

    // run MCTS for a few iterations
    mcts_search(root, 1000);
    printf("MCTS search completed.\n");
    printf("Root visits: %d, Total value: %.2f\n", root->visits, root->total_value);

    // Print stats for immediate children
    for (int i = 0; i < NUM_ACTIONS; i++) {
        node *child = root->children[i];
        if (child) {
            printf(
                "Action %d: Visits=%d, Value=%.2f, WinRate=%.2f%%\n", i,
                child->visits, child->total_value,
                (child->total_value / child->visits) * 100.0
            );
        }
    }

    action best = mcts_best_action(root);
    printf("Best Action recommended: %d\n", best);

    // 5. Cleanup
    mcts_free(root);
    return 0;
}
