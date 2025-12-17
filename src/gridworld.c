#include "gridworld.h"


// global grid: flattened 1D array
static int map[GRID_WIDTH * GRID_HEIGHT];

void init_grid(unsigned int seed, double obstacle_prob) {
    // set the global seed for reproducibility
    srand(seed);

    // initialize the grid with empty cells
    memset(map, EMPTY, sizeof(map));

    int total_cells = GRID_WIDTH * GRID_HEIGHT;
    int start_idx = 0;
    int goal_idx = total_cells - 1;

    // randomly place obstacles
    for (int i = 0; i < total_cells; i++) {
        // skip start and goal positions
        if (i == start_idx || i == goal_idx) {
            continue;
        }

        if ((double)rand() / RAND_MAX < obstacle_prob) {
            map[i] = OBSTACLE;
        }
    }

    // set start and goal positions
    map[0] = START;
    map[(GRID_HEIGHT - 1) * GRID_WIDTH + (GRID_WIDTH - 1)] = GOAL;
}

game_state start_state(void) {
    game_state state = {0, 0, false};
    return state;
}
// check if the given action is valid for the state
bool valid_move(game_state state, action act) {
    int new_x = state.x;
    int new_y = state.y;

    // calculate new position based on action
    switch (act) {
        case UP:
            new_y -= 1;
            break;
        case DOWN:
            new_y += 1;
            break;
        case LEFT:
            new_x -= 1;
            break;
        case RIGHT:
            new_x += 1;
            break;
        default:
            return false;
    }

    // check bounds
    if (new_x < 0 || new_x >= GRID_WIDTH || new_y < 0 || new_y >= GRID_HEIGHT) {
        return false;
    }

    // check for obstacles
    if (map[new_y * GRID_WIDTH + new_x] == OBSTACLE) {
        return false;
    }

    return true;
}

// execute an action and return the new state
game_state step(game_state state, action act) {
    // if the move is invalid, return the same state
    if (!valid_move(state, act)) {
        return state;
    }

    game_state next = state;

    // update position based on action
    switch (act) {
        case UP:
            next.y -= 1;
            break;
        case DOWN:
            next.y += 1;
            break;
        case LEFT:
            next.x -= 1;
            break;
        case RIGHT:
            next.x += 1;
            break;
        default:
            break;
    }

    // check if reached goal
    if (is_terminal(next)) {
        next.terminal = true;
    }

    return next;
}

// check if the goal has been reached
bool is_terminal(game_state state) {
    return map[state.y * GRID_WIDTH + state.x] == GOAL;
}

// print grid and agent position
void draw_grid(game_state state) {
    printf("\n---State---\n");
    for (int y = 0; y < GRID_HEIGHT; y++) {
        for (int x = 0; x < GRID_WIDTH; x++) {
            if (state.x == x && state.y == y) {
                printf(" @ "); // Agent's position
            }
            else {
                switch (map[y * GRID_WIDTH + x]) {
                    case EMPTY:
                        printf(" . ");
                        break;
                    case OBSTACLE:
                        printf(" # ");
                        break;
                    case START:
                        printf(" S ");
                        break;
                    case GOAL:
                        printf(" G ");
                        break;
                    default:
                        printf(" ? ");
                        break;
                }
            }
        }
        printf("\n");
    }

    printf("-----------\n");
}
