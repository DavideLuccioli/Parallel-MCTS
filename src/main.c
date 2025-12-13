#include "gridworld.h"
#include "mcts.h"
#include <time.h>

#define MAX_STEPS 50

int main(int argc, char *argv[]) {
    // Setup Logging
    FILE *log_file = fopen("logs/game_trace.csv", "w");
    if (!log_file) {
        fprintf(stderr, "Failed to open log file");
        return 1;
    }
    fprintf(log_file, "Step,X,Y,Visits,BestAction,WinRate\n");

    // 2. Init
    srand((unsigned int)time(NULL));
    init_grid();
    game_state current_state = start_state();

    draw_grid(current_state);

    int steps = 0;
    printf("Starting game loop...\n");
    while (!current_state.terminal && steps < MAX_STEPS) {

        // Create root node for MCTS
        node *root = create_node(NULL, current_state, -1);

        // Run MCTS to get the best action
        mcts_search(root, 1000);
        action best_action = mcts_best_action(root);

        // Log current step
        node *best_child = root->children[best_action];
        double win_rate =
            best_child ? (best_child->total_value / best_child->visits) * 100.0
                       : 0.0;
        fprintf(
            log_file, "%d,%d,%d,%d,%d,%.2f\n", steps, current_state.x,
            current_state.y, root->visits, best_action, win_rate
        );

        // Execute the best action
        current_state = step(current_state, best_action);
        mcts_free(root);
        steps++;
        printf(
            "Step %d: Current Position (%d, %d)\n", steps, current_state.x,
            current_state.y
        );

        draw_grid(current_state);
    }

    if (current_state.terminal) {
        printf("Reached the goal in %d steps!\n", steps);
    } else {
        printf("Max steps reached without reaching the goal.\n");
    }

    fclose(log_file);
    return 0;
}
