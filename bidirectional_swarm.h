#ifndef BI_SWARM_H
#define BI_SWARM_H

#include "maze.h"

MazeResult maze_bi_swarm_solve(const int maze[MAZE_ROWS][MAZE_COLS]);

typedef struct {
    Position position; // node position
    int distance; // moves taken
    int score; // priority for exploration
} SwarmNode;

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