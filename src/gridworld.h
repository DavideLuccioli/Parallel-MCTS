#ifndef GRIDWORLD_H
#define GRIDWORLD_H

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// grid dimensions
#define GRID_WIDTH 60
#define GRID_HEIGHT 60

#define NUM_ACTIONS 4

// cell types
typedef enum {
    EMPTY,
    OBSTACLE,
    START,
    GOAL,
} cell_type;

// valid actions
typedef enum {
    UP,
    DOWN,
    LEFT,
    RIGHT,
} action;

typedef struct {
    int x, y;
    bool terminal;
} game_state;

// initialize global grid
void init_grid(unsigned int seed, double obstacle_prob);

// get the initial state
game_state start_state(void);

// check if the given action is valid for the state
bool valid_move(game_state state, action act);

// execute an action and return the new state
game_state step(game_state state, action act);

// check if the goal has been reached
bool is_terminal(game_state state);

// print grid and agent position
void draw_grid(game_state state);

#endif
