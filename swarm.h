#ifndef SWARM_H
#define SWARM_H

#include "maze.h"

MazeResult maze_swarm_solve(const int maze[MAZE_ROWS][MAZE_COLS]);
MazeResult maze_swarm_solve_parallel(const int maze[MAZE_ROWS][MAZE_COLS]);

typedef struct {
    Position position; // node position
    int distance; // moves taken
    int score; // priority for exploration
 } SwarmNode;

#endif // SWARM_H