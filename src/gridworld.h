#ifndef GRIDWORLD_H
#define GRIDWORLD_H

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

// grid dimensions
#define GRID_WIDTH 6
#define GRID_HEIGHT 6

// cell types
#define EMPTY 0
#define OBSTACLE 1
#define START 2
#define GOAL 3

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
void init_grid(void);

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
