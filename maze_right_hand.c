//Author: Jude Van Deveneter
//Date: 11/18/2026

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#include "maze_right_hand.h"

void maze_right_hand_solve(int **maze, int rows, int cols) {
    int start_row = -1, start_col = -1;
    // Implementation of the right-hand maze solving algorithm
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            // Example logic for right-hand maze solving
            if (maze[i][j] == '*') { // Assuming '*' represents the start point
                // starting position found
                start_row = i;
                start_col = j;
                break;
            }
        }
    }
    

    
}