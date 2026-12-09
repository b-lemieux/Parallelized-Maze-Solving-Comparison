#ifndef BI_SWARM_H
#define BI_SWARM_H

#include "maze.h"
#include "swarm.h" // get SwarmNode definition

MazeResult maze_bidirectional_swarm_solve(const int maze[MAZE_ROWS][MAZE_COLS]);
MazeResult maze_bidirectional_swarm_solve_parallel(const int maze[MAZE_ROWS][MAZE_COLS]);

// struct to hold the state of the swarm algorithms
typedef struct {
    SwarmNode *frontier; // array of nodes to explore
    Position *parent; // array to track parent positions for path reconstruction
    char *visited; // array to track visited positions
    int front_count; // number of nodes in frontier
    
    Position origin; // starting position of the swarm
    Position target; // target position of the swarm
} SwarmState;

#endif // BI_SWARM_H