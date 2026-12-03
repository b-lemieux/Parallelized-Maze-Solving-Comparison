//Author: Jude Van Deveneter
//Date: 12/2/2026

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#include "bredth.h"

static int can_move(const int maze[MAZE_ROWS][MAZE_COLS], int row, int col){
    if (row < 0 || row >= MAZE_ROWS || col < 0 || col >= MAZE_COLS)
        return 0;

    return maze[row][col] != WALL;
}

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

// 
MazeResult maze_bredth_solve(const int maze[MAZE_ROWS][MAZE_COLS]){


}