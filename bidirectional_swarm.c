//Author: Brady Lemieux
//Date: 12/6/2026

#include "bidirectional_swarm.h"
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

// total distance from current position to goal (Manhattan distance)
static int goal_distance(Position current, Position goal){
    return abs(current.row - goal.row) + abs(current.col - goal.col);
}

// simplify indexing of positions in array
static int position_index(Position pos){
    return pos.row * MAZE_COLS + pos.col;
}

// making function since it happens twice now
static int init_swarm(SwarmState *swarm, Position start, Position goal) {
    const int total = MAZE_ROWS * MAZE_COLS;

    swarm->frontier = malloc(total * sizeof(SwarmNode));
    swarm->parent = malloc(total * sizeof(Position));
    swarm->visited = calloc(total, sizeof(char));

    // verify memory allocation
    if (swarm->frontier == NULL || swarm->parent == NULL || swarm->visited == NULL) {
        free(swarm->frontier);
        free(swarm->parent);
        free(swarm->visited);
        return 0;
    }

    swarm->origin = start;
    swarm->target = goal;
    swarm->front_count = 0;

    // add origin to frontier
    swarm->frontier[swarm->front_count++] = (SwarmNode){start, 0, 2 * goal_distance(start, goal)};
    swarm->visited[position_index(start)] = 1;

    return 1;
}

// clean up swarm memory
static void free_swarm(SwarmState *swarm) {
    free(swarm->frontier);
    free(swarm->parent);
    free(swarm->visited);
}

// exploration done in function to allow taking turns
static int expand_swarm(const int maze[MAZE_ROWS][MAZE_COLS], SwarmState *swarm, const SwarmState *other, Position *meeting_point, MazeResult *result) {
    if (swarm->front_count == 0) {
        return 0; // no more nodes to explore
    }

    // select the best node to explore
    int best = find_best_node(swarm->frontier, swarm->front_count);
    SwarmNode current_node = swarm->frontier[best];

    // overwrite selected node with last node while decreasing count
    swarm->frontier[best] = swarm->frontier[--swarm->front_count];

    result->visited++;

    // explore neighbors
    for (int d = 0; d < 4; d++) {
        int next_row = current_node.position.row + row_move[d];
        int next_col = current_node.position.col + col_move[d];

        if (!can_move(maze, next_row, next_col)) {
            continue;
        }

        Position next_position = {next_row, next_col};

        int index = position_index((Position){next_row, next_col});

        if (swarm->visited[index]) {
            continue;
        }

        // record where cell discovered
        swarm->visited[index] = 1;

        swarm->parent[index] = current_node.position;

        // calculate new score
        int distance = current_node.distance + 1;
        int score = distance + 2 * goal_distance(next_position, swarm->target); // weighted towards distance to goal

        // add new node to frontier
        swarm->frontier[swarm->front_count++] = (SwarmNode){next_position, distance, score};

        // check if swarms have met instead of goal
        if (other->visited[index]) {
            *meeting_point = next_position;
            return 1; // meeting point found
        }
    }

    return 0; // exploration continues
}

// parallel implementation
static int expand_swarm_parallel(const int maze[MAZE_ROWS][MAZE_COLS], SwarmState *swarm, Position discovered[4]) {
    if (swarm->front_count == 0) {
        return 0; // no more nodes to explore
    }

    int discovered_count = 0;
    
    // select the best node to explore
    int best = find_best_node(swarm->frontier, swarm->front_count);
    SwarmNode current_node = swarm->frontier[best];

    // overwrite selected node with last node while decreasing count
    swarm->frontier[best] = swarm->frontier[--swarm->front_count];

    // explore neighbors
    for (int d = 0; d < 4; d++) {
        int next_row = current_node.position.row + row_move[d];
        int next_col = current_node.position.col + col_move[d];

        if (!can_move(maze, next_row, next_col)) {
            continue;
        }

        Position next_position = {next_row, next_col};

        int index = position_index((Position){next_row, next_col});

        if (swarm->visited[index]) {
            continue;
        }

        // record where cell discovered
        swarm->visited[index] = 1;

        swarm->parent[index] = current_node.position;

        // calculate new score
        int distance = current_node.distance + 1;
        int score = distance + 2 * goal_distance(next_position, swarm->target); // weighted towards distance to goal

        // add new node to frontier
        swarm->frontier[swarm->front_count++] = (SwarmNode){next_position, distance, score};

        discovered[discovered_count++] = next_position;
    }

    return discovered_count; // exploration continues
}

// function to check intersections
static int check_intersections(const SwarmState *other, Position discovered[4], int discovered_count, Position *meeting_point) {
    for (int i = 0; i < discovered_count; i++) {
        int index = position_index(discovered[i]);

        if (other->visited[index]) {
            *meeting_point = discovered[i];
            return 1;
        }
    }
    return 0;
}

// helper function for path length
static int path_length(const SwarmState *swarm, Position current) {
    int length = 1;

    while (current.row != swarm->origin.row || current.col != swarm->origin.col) {
        current = swarm->parent[position_index(current)];
        length++;
    }

    return length;
}

static void reconstruct_path(const SwarmState *forward, const SwarmState *backward, Position meeting_point, MazeResult *result) {
    int forward_length = path_length(forward, meeting_point);
    int backward_length = path_length(backward, meeting_point);
    int total_length = forward_length + backward_length - 1; // meeting point counted twice

    result->path = malloc(total_length * sizeof(Position));

    if (result->path == NULL) {
        result->found = 0; // failed to allocate memory for path
        return;
    }

    result->length = total_length;

    Position current = meeting_point;
    
    // construct forward path (array is filled from the end to the meeting point)
    for (int i = forward_length - 1; i >= 0; i--) {
        result->path[i] = current;

        if (i > 0) {
            current = forward->parent[position_index(current)];
        }
    }

    // reset current to meeting point
    current = meeting_point;

    // Construct backward path (array is filled from the meeting point to the end)
    for (int i = forward_length; i < total_length; i++) {
        current = backward->parent[position_index(current)];
        result->path[i] = current;
    }
}

MazeResult maze_bidirectional_swarm_solve(const int maze[MAZE_ROWS][MAZE_COLS]){
    MazeResult result = {NULL, 0, 0, 0};

    Position start = find_position(maze, START);
    Position goal = find_position(maze, GOAL);

    if (start.row < 0 || goal.row < 0) {
        printf("Bidirectional Swarm: Start or goal not found.\n");
        return result;
    }

    SwarmState forward, backward;

    // initialize forward swarm
    if (!init_swarm(&forward, start, goal)) { // forward search
        printf("Bidirectional Swarm: Failed to initialize forward swarm.\n");
        return result;
    }
    // initialize backward swarm
    if (!init_swarm(&backward, goal, start)) { // reverse the direction for backward search
        free_swarm(&forward);
        printf("Bidirectional Swarm: Failed to initialize backward swarm.\n");
        return result;
    }

    Position meeting_point = {-1, -1};

    // ## Explore until goal found or no more nodes to explore ##
    while (forward.front_count > 0 && backward.front_count > 0) {
        // expand from start
        if (expand_swarm(maze, &forward, &backward, &meeting_point, &result)) {
            result.found = 1;
            break;
        }

        // expand from goal
        if (expand_swarm(maze, &backward, &forward, &meeting_point, &result)) {
            result.found = 1;
            break;
        }
    }

    // reconstruct path if meeting point found
    if (result.found) {
        reconstruct_path(&forward, &backward, meeting_point, &result);
    }

    // release allocated memory
    free_swarm(&forward);
    free_swarm(&backward);
    
    return result;
}

MazeResult maze_bidirectional_swarm_solve_parallel(const int maze[MAZE_ROWS][MAZE_COLS]){
    MazeResult result = {NULL, 0, 0, 0};

    Position start = find_position(maze, START);
    Position goal = find_position(maze, GOAL);

    if (start.row < 0 || goal.row < 0) {
        printf("Bidirectional Swarm: Start or goal not found.\n");
        return result;
    }

    SwarmState forward, backward;

    // initialize forward swarm
    if (!init_swarm(&forward, start, goal)) { // forward search
        printf("Bidirectional Swarm: Failed to initialize forward swarm.\n");
        return result;
    }
    // initialize backward swarm
    if (!init_swarm(&backward, goal, start)) { // reverse the direction for backward search
        free_swarm(&forward);
        printf("Bidirectional Swarm: Failed to initialize backward swarm.\n");
        return result;
    }

    Position meeting_point = {-1, -1};

    Position forward_discovered[4];
    Position backward_discovered[4];

    int forward_count = 0;
    int backward_count = 0;

    // flag for if the frontiers have met
    int done = 0;

    #pragma omp parallel num_threads(2)
    // ## Explore until goal found or no more nodes to explore ##
    while (!done) {

        #pragma omp sections  
        {      
            #pragma omp section
            {
                // expand from start
                forward_count = expand_swarm_parallel(maze, &forward, forward_discovered);
            }
        
            #pragma omp section
            {
                // expand from goal
                backward_count = expand_swarm_parallel(maze, &backward, backward_discovered);
            }
        }

        // run individually after sections (all threads can see value before running again)
        #pragma omp single
        {
            result.visited += 2;
            if (check_intersections(&backward, forward_discovered, forward_count, &meeting_point) ||
                check_intersections(&forward, backward_discovered, backward_count, &meeting_point)) {
                result.found = 1;
                done = 1;
            }

            if (forward.front_count == 0 || backward.front_count == 0) {
                done = 1;
            }
        }
    }

    // reconstruct path if meeting point found
    if (result.found) {
        reconstruct_path(&forward, &backward, meeting_point, &result);
    }

    // release allocated memory
    free_swarm(&forward);
    free_swarm(&backward);
    
    return result;
}