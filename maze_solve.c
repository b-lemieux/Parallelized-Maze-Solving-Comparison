// Authors: Brady Lemieux & Jude Van Deventer
// Date: 12/2/26
// Description: Implementation file for the maze solving algorithms

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <omp.h>
#include <papi.h>

// Solving algorithms
#include "swarm.h"
#include "bidirectional_swarm.h"
#include "maze_right_hand.h"
#include "maze_left_hand.h"
#include "bredth.h"
#include "depth.h"
#include "maze.h"



/*
 * Free memory allocated by either algorithm.
 */
static void free_result(MazeResult *result){
    free(result->path);

    result->path = NULL;
    result->length = 0;
}

/*
 * Validate the returned path.
 */
static int validate_path(const int maze[MAZE_ROWS][MAZE_COLS], const MazeResult *result){
    if (!result->found || result->path == NULL || result->length < 1) {
        return 0;
    }

    Position start = {-1, -1};
    Position goal = {-1, -1};

    // Find start and goal.
    for (int r = 0; r < MAZE_ROWS; r++) {
        for (int c = 0; c < MAZE_COLS; c++) {

            if (maze[r][c] == START)
                start = (Position){r, c};

            if (maze[r][c] == GOAL)
                goal = (Position){r, c};
        }
    }

    // Check starting position.
    if (result->path[0].row != start.row || result->path[0].col != start.col) {
        return 0;
    }

    // Check ending position.
    Position last = result->path[result->length - 1];

    if (last.row != goal.row || last.col != goal.col) {
        return 0;
    }

    // Validate every position and movement.
    for (int i = 0; i < result->length; i++) {

        Position current = result->path[i];

        if (current.row < 0 || current.row >= MAZE_ROWS || current.col < 0 || current.col >= MAZE_COLS) {
            return 0;
        }

        if (maze[current.row][current.col] == WALL) {
            return 0;
        }

        if (i > 0) {

            Position previous = result->path[i - 1];

            int distance = abs(current.row - previous.row) + abs(current.col - previous.col);

            if (distance != 1) {
                return 0;
            }
        }
    }

    return 1;
}

/*
 * Print algorithm results.
 */
static void print_result(const char *name, const MazeResult *result, double elapsed, const int maze[MAZE_ROWS][MAZE_COLS]){
    printf("\n====================================\n");
    printf("%s\n", name);
    printf("====================================\n");

    printf("Solution found: %s\n", result->found ? "YES" : "NO");

    printf("States visited: %d\n", result->visited);

    printf("Path length: %d\n", result->length);

    printf("Execution time: %.9f seconds\n", elapsed);

    if (result->found) {
        printf("Path validation: %s\n", validate_path(maze, result) ? "PASS" : "FAIL");
    }
    else {
        printf("Path validation: NOT AVAILABLE\n");
    }
}

static void print_speedup(const char *name, double serial_time, double parallel_time){
    if (parallel_time > 0.0) {
        double speedup = serial_time / parallel_time;

        printf("\n%s Speedup: %.3fx\n", name, speedup);
    }
}

/*
 * Print the maze with the solution path overlaid.
 */
static void print_maze_solution(const int maze[MAZE_ROWS][MAZE_COLS], const MazeResult *result){
    if (result == NULL || !result->found || result->path == NULL) {
        printf("\nNo solution available to display.\n");
        return;
    }

    // Create a copy of the maze for displaying the solution.
    char display[MAZE_ROWS][MAZE_COLS];

    for (int r = 0; r < MAZE_ROWS; r++) {
        for (int c = 0; c < MAZE_COLS; c++) {
            if (maze[r][c] == WALL) {
                display[r][c] = '#';
            }
            else if (maze[r][c] == START) {
                display[r][c] = '*';
            }
            else if (maze[r][c] == GOAL) {
                display[r][c] = '$';
            }
            else {
                display[r][c] = '.';
            }
        }
    }

    // Overlay the solution path.
    for (int i = 0; i < result->length; i++) {
        int row = result->path[i].row;
        int col = result->path[i].col;

        // Do not overwrite the start or goal.
        if (display[row][col] != '*' && display[row][col] != '$') {
            display[row][col] = 'o';
        }
    }

    // Print the maze.
    printf("\n");

    for (int r = 0; r < MAZE_ROWS; r++) {
        for (int c = 0; c < MAZE_COLS; c++) {
            printf("%c ", display[r][c]);
        }
        printf("\n");
    }
}



/*
 * Main program.
 */
int main(void){
    printf("ECE 574 Maze Solver\n");

    // Results for serial execution.
    MazeResult left_serial_result;
    MazeResult right_serial_result;
    MazeResult swarm_serial_result;
    MazeResult bidir_swarm_serial_result;
    MazeResult depth_serial_result;
    MazeResult bredth_serial_result;

    // Results for parallel execution.
    MazeResult left_parallel_result;
    MazeResult right_parallel_result;
    MazeResult swarm_parallel_result;
    MazeResult bidir_swarm_parallel_result;
    MazeResult depth_parallel_result;
    MazeResult bredth_parallel_result;

    // Timing variables.
    long long left_serial_start, left_serial_end;
    long long right_serial_start, right_serial_end;
    long long swarm_serial_start, swarm_serial_end;
    long long bidir_swarm_serial_start, bidir_swarm_serial_end;
    long long depth_serial_start, depth_serial_end;
    long long bredth_serial_start, bredth_serial_end;

    long long left_parallel_start, left_parallel_end;
    long long right_parallel_start, right_parallel_end;
    long long swarm_parallel_start, swarm_parallel_end;
    long long bidir_swarm_parallel_start, bidir_swarm_parallel_end;
    long long depth_parallel_start, depth_parallel_end;
    long long bredth_parallel_start, bredth_parallel_end;

    long long serial_start, serial_end;
    long long parallel_start, parallel_end;

    long long four_serial_start, four_serial_end;
    long long four_parallel_start, four_parallel_end;

    double left_serial_time;
    double right_serial_time;
    double swarm_serial_time;
    double bidir_swarm_serial_time;
    double depth_serial_time;
    double bredth_serial_time;
    double left_parallel_time;
    double right_parallel_time;
    double swarm_parallel_time;
    double bidir_swarm_parallel_time;
    double depth_parallel_time;
    double bredth_parallel_time;


    double serial_total_time;
    double parallel_total_time;
    double four_serial_total_time;
    double four_parallel_total_time;


    // ==========================================
    // SERIAL EXECUTION
    // ==========================================

    printf("\nRunning algorithms serially...\n");

    serial_start = PAPI_get_real_usec();
    four_serial_start = PAPI_get_real_usec();

    // LEFT-HAND
    left_serial_start = PAPI_get_real_usec();

    left_serial_result = maze_left_hand_solve(maze);

    left_serial_end = PAPI_get_real_usec();

    left_serial_time = (double)(left_serial_end - left_serial_start) / 1000000.0;


    // RIGHT-HAND
    right_serial_start = PAPI_get_real_usec();

    right_serial_result = maze_right_hand_solve(maze);

    right_serial_end = PAPI_get_real_usec();

    right_serial_time = (double)(right_serial_end - right_serial_start) / 1000000.0;

        
    // Depth

    depth_serial_start = PAPI_get_real_usec();

    depth_serial_result = maze_depth_solve(maze);

    depth_serial_end = PAPI_get_real_usec();

    depth_serial_time = (double)(depth_serial_end - depth_serial_start) / 1000000.0;


    // Bredth

    bredth_serial_start = PAPI_get_real_usec();

    bredth_serial_result = maze_bredth_solve(maze);

    bredth_serial_end = PAPI_get_real_usec();

    bredth_serial_time = (double)(bredth_serial_end - bredth_serial_start) / 1000000.0;

    four_serial_end = PAPI_get_real_usec();

    // SWARM
    swarm_serial_start = PAPI_get_real_usec();

    swarm_serial_result = maze_swarm_solve(maze);

    swarm_serial_end = PAPI_get_real_usec();

    swarm_serial_time = (double)(swarm_serial_end - swarm_serial_start) / 1000000.0;

    // BIDIRECTIONAL SWARM
    bidir_swarm_serial_start = PAPI_get_real_usec();

    bidir_swarm_serial_result = maze_bidirectional_swarm_solve(maze);

    bidir_swarm_serial_end = PAPI_get_real_usec();

    bidir_swarm_serial_time = (double)(bidir_swarm_serial_end - bidir_swarm_serial_start) / 1000000.0;

    bidir_swarm_serial_time = (double)(bidir_swarm_serial_end - bidir_swarm_serial_start) / 1000000.0;



    // TOTAL SERIAL TIME
    serial_end = PAPI_get_real_usec();

    serial_total_time = (double)(serial_end - serial_start) / 1000000.0;

    four_serial_total_time = (double)(four_serial_end - four_serial_start) / 1000000.0;


    // ==========================================
    // PARALLEL EXECUTION
    // ==========================================

    printf("\nRunning algorithms in parallel...\n");

    // Request OpenMP threads.
    omp_set_dynamic(0);
    omp_set_num_threads(2);

    parallel_start = PAPI_get_real_usec();

    four_parallel_start = PAPI_get_real_usec();

    #pragma omp parallel sections
    {
        // LEFT-HAND THREAD
        #pragma omp section
        {
            left_parallel_start = PAPI_get_real_usec();

            left_parallel_result = maze_left_hand_solve(maze);

            left_parallel_end = PAPI_get_real_usec();

            left_parallel_time = (double)(left_parallel_end - left_parallel_start) / 1000000.0;
        }

        // RIGHT-HAND THREAD
        #pragma omp section
        {
            right_parallel_start = PAPI_get_real_usec();

            right_parallel_result = maze_right_hand_solve(maze);

            right_parallel_end = PAPI_get_real_usec();

            right_parallel_time = (double)(right_parallel_end - right_parallel_start) / 1000000.0;
        }

        // depth thread
        #pragma omp section
        {
            depth_parallel_start = PAPI_get_real_usec();

            depth_parallel_result = maze_depth_solve(maze);

            depth_parallel_end = PAPI_get_real_usec();

            depth_parallel_time = (double)(depth_parallel_end - depth_parallel_start) / 1000000.0;
        }

        // bredth thread
        #pragma omp section
        {
            bredth_parallel_start = PAPI_get_real_usec();

            bredth_parallel_result = maze_bredth_solve(maze);

            bredth_parallel_end = PAPI_get_real_usec();

            bredth_parallel_time = (double)(bredth_parallel_end - bredth_parallel_start) / 1000000.0;
        }

    }

    four_parallel_end = PAPI_get_real_usec();

    // SWARM PARALLEL
    swarm_parallel_start = PAPI_get_real_usec();

    swarm_parallel_result = maze_swarm_solve_parallel(maze);

    swarm_parallel_end = PAPI_get_real_usec();

    swarm_parallel_time = (double)(swarm_parallel_end - swarm_parallel_start) / 1000000.0;

    // BIDIRECTIONAL SWARM PARALLEL
    bidir_swarm_parallel_start = PAPI_get_real_usec();

    bidir_swarm_parallel_result = maze_bidirectional_swarm_solve_parallel(maze);

    bidir_swarm_parallel_end = PAPI_get_real_usec();

    bidir_swarm_parallel_time = (double)(bidir_swarm_parallel_end - bidir_swarm_parallel_start) / 1000000.0;

    parallel_end = PAPI_get_real_usec();

    parallel_total_time = (double)(parallel_end - parallel_start) / 1000000.0;
    four_parallel_total_time = (double)(four_parallel_end - four_parallel_start) / 1000000.0;


    // ==========================================
    // PRINT RESULTS
    // ==========================================

    printf("\n\n========== SERIAL RESULTS ==========\n");

    print_result(
        "LEFT-HAND SERIAL",
        &left_serial_result,
        left_serial_time,
        maze
    );

    print_result(
        "RIGHT-HAND SERIAL",
        &right_serial_result,
        right_serial_time,
        maze
    );

    print_result(
        "DEPTH SERIAL",
        &depth_serial_result,
        depth_serial_time,
        maze
    );

    print_result(
        "BREDTH SERIAL",
        &bredth_serial_result,
        bredth_serial_time,
        maze
    );

    print_result(
        "SWARM SERIAL",
        &swarm_serial_result,
        swarm_serial_time,
        maze
    );

    print_result(
        "BIDIRECTIONAL SWARM SERIAL",
        &bidir_swarm_serial_result,
        bidir_swarm_serial_time,
        maze
    );


    printf("\nTotal serial execution time: %.9f seconds\n", serial_total_time);
    printf("\nTotal serial time for basic 4: %.9f seconds\n", four_serial_total_time);


    printf("\n\n========== PARALLEL RESULTS ==========\n");

    print_result(
        "LEFT-HAND PARALLEL",
        &left_parallel_result,
        left_parallel_time,
        maze
    );

    print_result(
        "RIGHT-HAND PARALLEL",
        &right_parallel_result,
        right_parallel_time,
        maze
    );

    print_result(
        "DEPTH PARALLEL",
        &depth_parallel_result,
        depth_parallel_time,
        maze
    );

    print_result(
        "BREDTH PARALLEL",
        &bredth_parallel_result,
        bredth_parallel_time,
        maze
    );

    print_result(
        "SWARM PARALLEL",
        &swarm_parallel_result,
        swarm_parallel_time,
        maze
    );
    print_speedup("SWARM", swarm_serial_time, swarm_parallel_time);

    print_result(
        "BIDIRECTIONAL SWARM PARALLEL",
        &bidir_swarm_parallel_result,
        bidir_swarm_parallel_time,
        maze
    );
    print_speedup("BIDIRECTIONAL SWARM", bidir_swarm_serial_time, bidir_swarm_parallel_time);


    printf("\nTotal parallel execution time: %.9f seconds\n", parallel_total_time);
    printf("\nBasic 4 parallel execution time: %.9f seconds\n", four_parallel_total_time);


    // ==========================================
    // PERFORMANCE COMPARISON
    // ==========================================

    printf("\n\n========== PERFORMANCE COMPARISON ==========\n");

    if (parallel_total_time > 0.0) {
        double total_speedup = serial_total_time / parallel_total_time;
        double four_speedup = four_serial_total_time / four_parallel_total_time;

        printf("Four Serial time:   %.9f seconds\n", four_serial_total_time);
        printf("Four Parallel time: %.9f seconds\n", four_parallel_total_time);
        printf("Four Speedup:       %.3fx\n\n", four_speedup);

        printf("Total Serial time:   %.9f seconds\n", serial_total_time);
        printf("Total Parallel time: %.9f seconds\n", parallel_total_time);
        printf("Total Speedup:       %.3fx\n", total_speedup);
    }


    // ==========================================
    // DISPLAY MAZE SOLUTIONS
    // ==========================================

    //printf("\nLEFT-HAND:");
    //print_maze_solution(maze, &left_serial_result);

    /*printf("\nRIGHT-HAND:");
    print_maze_solution(maze, &right_serial_result);
    
    printf("\nDEPTH:");
    print_maze_solution(maze, &depth_serial_result);

    printf("\nBREADTH:");
    print_maze_solution(maze, &bredth_serial_result);

    printf("\nSWARM:");
    print_maze_solution(maze, &swarm_serial_result);

    printf("\nBIDIRECTIONAL SWARM:");
    print_maze_solution(maze, &bidir_swarm_serial_result);*/




    // ==========================================
    // FREE MEMORY
    // ==========================================

    free_result(&left_serial_result);
    free_result(&right_serial_result);
    free_result(&swarm_serial_result);
    free_result(&left_parallel_result);
    free_result(&right_parallel_result);
    free_result(&bidir_swarm_serial_result);
    free_result(&bidir_swarm_parallel_result);
    free_result(&depth_serial_result);
    free_result(&bredth_serial_result);
    free_result(&depth_parallel_result);
    free_result(&bredth_parallel_result);

    return 0;
}
