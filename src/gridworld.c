#include "gridworld.h"

// global grid: flattened 1D array
static int map[GRID_WIDTH * GRID_HEIGHT];

void init_grid(void) {
    memset(map, EMPTY, sizeof(map));

    // set start and goal positions
    map[0] = START;
    map[(GRID_HEIGHT - 1) * GRID_WIDTH + (GRID_WIDTH - 1)] = GOAL;

    // Add obstacles to create a maze-like environment for 20x20 grid
    // Vertical wall 1
    for (int y = 2; y < 12; y++) {
        map[y * GRID_WIDTH + 4] = OBSTACLE;
    }
    // Vertical wall 2
    for (int y = 8; y < 18; y++) {
        map[y * GRID_WIDTH + 10] = OBSTACLE;
    }
    // Vertical wall 3
    for (int y = 2; y < 14; y++) {
        map[y * GRID_WIDTH + 15] = OBSTACLE;
    }
    // Horizontal wall 1
    for (int x = 6; x < 14; x++) {
        map[5 * GRID_WIDTH + x] = OBSTACLE;
    }
    // Horizontal wall 2
    for (int x = 2; x < 10; x++) {
        map[12 * GRID_WIDTH + x] = OBSTACLE;
    }
    // Horizontal wall 3
    for (int x = 12; x < 19; x++) {
        map[16 * GRID_WIDTH + x] = OBSTACLE;
    }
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
