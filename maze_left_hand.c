//Author: Jude Van Deveneter
//Date: 12/2/2026



#include "maze_left_hand.h"
#include <stdio.h>
#include <stdlib.h>

/*
 * Direction:
 * 0 = North
 * 1 = East
 * 2 = South
 * 3 = West
 */

static const int row_move[] = {-1, 0, 1, 0};
static const int col_move[] = {0, 1, 0, -1};

/*
 * Checks whether a position is inside the maze
 * and is not a wall.
 */
static int can_move(const int maze[MAZE_ROWS][MAZE_COLS], int row, int col){
    if (row < 0 || row >= MAZE_ROWS || col < 0 || col >= MAZE_COLS)
        return 0;

    return maze[row][col] != WALL;
}

/*
 * Finds the start or exit position.
 */
static Position find_position(const int maze[MAZE_ROWS][MAZE_COLS], int target){
    for (int r = 0; r < MAZE_ROWS; r++) {
        for (int c = 0; c < MAZE_COLS; c++) {
            if (maze[r][c] == target) {
                return (Position){r, c};
            }
        }
    }

    return (Position){-1, -1};
}

MazeResult  maze_left_hand_solve(const int maze[MAZE_ROWS][MAZE_COLS]){
    MazeResult result = {NULL, 0, 0, 0};

    const int total = MAZE_ROWS * MAZE_COLS;
    const int max_states = total * 4;

    Position start = find_position(maze, START);
    Position goal = find_position(maze, GOAL);

    if (start.row < 0 || goal.row < 0) {
        printf("Left-hand: Start or goal not found.\n");
        return result;
    }

    /*
     * Track visited position + direction combinations.
     * This prevents infinite loops.
     */
    char *visited = calloc(max_states, sizeof(char));

    Position *path = malloc((max_states + 1) * sizeof(Position));

    if (visited == NULL || path == NULL) {
        free(visited);
        free(path);
        return result;
    }

    Position current = start;

    // Start facing East.
    int direction = 1;

    int steps = 0;

    path[steps++] = current;

    /*
     * Left-hand movement priority:
     * Left, Straight, Right, Back.
     */
    const int turn_order[] = {3, 0, 1, 2};

    while (result.visited < max_states) {

        // Check if exit was reached.
        if (current.row == goal.row &&
            current.col == goal.col) {
            result.found = 1;
            break;
        }

        int state = (current.row * MAZE_COLS + current.col) * 4 + direction;

        // Stop if this exact state was already visited.
        if (visited[state]) {
            break;
        }

        visited[state] = 1;
        result.visited++;

        int moved = 0;

        for (int i = 0; i < 4; i++) {

            int new_direction = (direction + turn_order[i]) % 4;

            int next_row = current.row + row_move[new_direction];
            int next_col = current.col + col_move[new_direction];

            if (!can_move(maze, next_row, next_col)) {
                continue;
            }

            current.row = next_row;
            current.col = next_col;

            direction = new_direction;

            path[steps++] = current;

            moved = 1;
            break;
        }

        if (!moved) {
            break;
        }
    }

    if (result.found) {
        result.path = path;
        result.length = steps;
    } else {
        free(path);
    }

    free(visited);

    return result;
}
