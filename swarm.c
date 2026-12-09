//Author: Brady Lemieux
//Date: 12/2/2026

#include "swarm.h"
#include <stdio.h>
#include <stdlib.h>

#include <omp.h>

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


// Find lowest score node in frontier
static int find_best_node(SwarmNode *frontier, int size){
    int best = 0;
    for (int i = 1; i < size; i++) {
        if (frontier[i].score < frontier[best].score) {
            best = i;
        }
    }

    return best;
}

// Most effective function to parallelize
static int find_best_node_parallel(SwarmNode *frontier, int size){
    int best = 0;

    // run normal function for small enough samples (avoid omp overhead)
    if (size < 128) {
        return find_best_node(frontier, size);
    }

    #pragma omp parallel
    {
        int local_best = -1;

        #pragma omp for
        for (int i = 1; i < size; i++) {
            if (local_best == -1 || frontier[i].score < frontier[local_best].score) {
                local_best = i;
            }
        }

        #pragma omp critical
        {
            if (local_best != -1) {
                if (frontier[local_best].score < frontier[best].score || (frontier[local_best].score == frontier[best].score && best > local_best)) {
                    best = local_best;

                }
            }
        }
    }

    return best;
}

static int goal_distance(Position current, Position goal){
    return abs(current.row - goal.row) + abs(current.col - goal.col);
}

MazeResult  maze_swarm_solve(const int maze[MAZE_ROWS][MAZE_COLS]){
    MazeResult result = {NULL, 0, 0, 0};

    const int total = MAZE_ROWS * MAZE_COLS;

    Position start = find_position(maze, START);
    Position goal = find_position(maze, GOAL);

    if (start.row < 0 || goal.row < 0) {
        printf("Swarm: Start or goal not found.\n");
        return result;
    }

    // allocate memory for swarm parameters
    SwarmNode *frontier = malloc(total * sizeof(SwarmNode)); // holds potential exploration cells (can be sorted by score)
    Position *parent = malloc(total * sizeof(Position)); // holds parent positions for backtracking (can build solution path)
    char *visited = calloc(total, sizeof(char)); // holds visited positions (prevents unnecessary re-exploration)

    // verify memory allocation
    if (frontier == NULL || parent == NULL || visited == NULL) {
        free(frontier);
        free(parent);
        free(visited);

        return result;
    }

    // ## initializing swarm ##
    int front_count = 0;

    // add starting position to frontier
    frontier[front_count++] = (SwarmNode){start, 0, 2 * goal_distance(start, goal)};
    visited[start.row * MAZE_COLS + start.col] = 1;

    int solution_length = 0; // store total moves taken to reach goal (if found)

    // ## Explore until goal found or no more nodes to explore ##
    while (front_count > 0) {
        // select the best node to explore
        int best = find_best_node(frontier, front_count);

        SwarmNode current_node = frontier[best];

        // overwrite selected node with last node while decreasing count
        frontier[best] = frontier[--front_count];

        result.visited++;

        // check for goal
        if (current_node.position.row == goal.row && current_node.position.col == goal.col) {
            solution_length = current_node.distance + 1;
            result.found = 1;
            break;
        }

        //explore neighbors
        for (int d = 0; d < 4; d++) {
            int next_row = current_node.position.row + row_move[d];
            int next_col = current_node.position.col + col_move[d];

            if (!can_move(maze, next_row, next_col)) {
                continue;
            }
            
            int index = next_row * MAZE_COLS + next_col;

            if (visited[index]) {
                continue;
            }

            visited[index] = 1;

            Position next_position = {next_row, next_col};

            // record where cell discovered
            parent[index] = current_node.position;

            // calculate new score
            int distance = current_node.distance + 1;
            int score = distance + 2 * goal_distance(next_position, goal); // favoring distance to goal

            // add new node to frontier
            frontier[front_count++] = (SwarmNode){next_position, distance, score};
        }
    }

    // construct solution path if goal found
    if (result.found) {
        // allocate result path memory
        result.path = malloc(solution_length * sizeof(Position));

        if (result.path != NULL) {
            Position current = goal;

            result.length = solution_length;

            // Store solution from start to goal
            for (int i = result.length - 1; i >= 0; i--) {
                result.path[i] = current;

                if (i > 0) {
                    current = parent[current.row * MAZE_COLS + current.col];
                }
            }
        } else {
            result.found = 0; // failed to allocate memory for path
        }
    }

    free(frontier);
    free(parent);
    free(visited);
    
    return result;
}

MazeResult  maze_swarm_solve_parallel(const int maze[MAZE_ROWS][MAZE_COLS]){
    MazeResult result = {NULL, 0, 0, 0};

    const int total = MAZE_ROWS * MAZE_COLS;

    Position start = find_position(maze, START);
    Position goal = find_position(maze, GOAL);

    if (start.row < 0 || goal.row < 0) {
        printf("Swarm: Start or goal not found.\n");
        return result;
    }

    // allocate memory for swarm parameters
    SwarmNode *frontier = malloc(total * sizeof(SwarmNode)); // holds potential exploration cells (can be sorted by score)
    Position *parent = malloc(total * sizeof(Position)); // holds parent positions for backtracking (can build solution path)
    char *visited = calloc(total, sizeof(char)); // holds visited positions (prevents unnecessary re-exploration)

    // verify memory allocation
    if (frontier == NULL || parent == NULL || visited == NULL) {
        free(frontier);
        free(parent);
        free(visited);

        return result;
    }

    // ## initializing swarm ##
    int front_count = 0;

    // add starting position to frontier
    frontier[front_count++] = (SwarmNode){start, 0, 2 * goal_distance(start, goal)};
    visited[start.row * MAZE_COLS + start.col] = 1;

    int solution_length = 0; // store total moves taken to reach goal (if found)

    // ## Explore until goal found or no more nodes to explore ##
    while (front_count > 0) {
        // select the best node to explore
        int best = find_best_node_parallel(frontier, front_count);

        SwarmNode current_node = frontier[best];

        // overwrite selected node with last node while decreasing count
        frontier[best] = frontier[--front_count];

        result.visited++;

        // check for goal
        if (current_node.position.row == goal.row && current_node.position.col == goal.col) {
            solution_length = current_node.distance + 1;
            result.found = 1;
            break;
        }

        //explore neighbors
        for (int d = 0; d < 4; d++) {
            int next_row = current_node.position.row + row_move[d];
            int next_col = current_node.position.col + col_move[d];

            if (!can_move(maze, next_row, next_col)) {
                continue;
            }
            
            int index = next_row * MAZE_COLS + next_col;

            if (visited[index]) {
                continue;
            }

            visited[index] = 1;

            Position next_position = {next_row, next_col};

            // record where cell discovered
            parent[index] = current_node.position;

            // calculate new score
            int distance = current_node.distance + 1;
            int score = distance + 2 * goal_distance(next_position, goal); // favoring distance to goal

            // add new node to frontier
            frontier[front_count++] = (SwarmNode){next_position, distance, score};
        }
    }

    // construct solution path if goal found
    if (result.found) {
        // allocate result path memory
        result.path = malloc(solution_length * sizeof(Position));

        if (result.path != NULL) {
            Position current = goal;

            result.length = solution_length;

            // Store solution from start to goal
            for (int i = result.length - 1; i >= 0; i--) {
                result.path[i] = current;

                if (i > 0) {
                    current = parent[current.row * MAZE_COLS + current.col];
                }
            }
        } else {
            result.found = 0; // failed to allocate memory for path
        }
    }

    free(frontier);
    free(parent);
    free(visited);
    
    return result;
}
