//Author: Jude Van Deveneter
//Date: 12/2/2026

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#include "bredth.h"

#define TOTAL_CELLS (MAZE_ROWS * MAZE_COLS)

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
    MazeResult result = {NULL, 0, 0, 0};

    Position start = find_position(maze, START);
    Position goal = find_position(maze, GOAL);

    if (start.row == -1 || goal.row == -1)
        return result;

    Position *queue = malloc(TOTAL_CELLS * sizeof(Position));
    Position *parent = malloc(TOTAL_CELLS * sizeof(Position));
    int *visited = calloc(TOTAL_CELLS, sizeof(int));

    if (!queue || !parent || !visited)
    {
        free(queue);
        free(parent);
        free(visited);
        return result;
    }

    int front = 0;
    int rear = 0;

    int start_index = start.row * MAZE_COLS + start.col;
    int goal_index = goal.row * MAZE_COLS + goal.col;

    queue[rear++] = start;
    visited[start_index] = 1;

    for (int i = 0; i < TOTAL_CELLS; i++)
    {
        parent[i].row = -1;
        parent[i].col = -1;
    }

    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};

    while (front < rear)
    {
        Position current = queue[front++];

        int current_index =
            current.row * MAZE_COLS + current.col;

        result.visited++;

        if (current_index == goal_index)
        {
            result.found = 1;
            break;
        }

        for (int direction = 0; direction < 4; direction++)
        {
            int next_row = current.row + dr[direction];
            int next_col = current.col + dc[direction];

            if (!can_move(maze, next_row, next_col))
                continue;

            int next_index =
                next_row * MAZE_COLS + next_col;

            if (visited[next_index])
                continue;

            visited[next_index] = 1;

            parent[next_index] = current;

            queue[rear++] = (Position){next_row, next_col};
        }
    }

    if (result.found)
    {
        int length = 0;
        int current_index = goal_index;

        while (current_index != start_index)
        {
            length++;

            Position current = parent[current_index];

            current_index =
                current.row * MAZE_COLS + current.col;
        }

        length++;

        result.path = malloc(length * sizeof(Position));

        if (result.path)
        {
            result.length = length;

            current_index = goal_index;

            for (int i = length - 1; i >= 0; i--)
            {
                result.path[i].row =
                    current_index / MAZE_COLS;

                result.path[i].col =
                    current_index % MAZE_COLS;

                if (current_index != start_index)
                {
                    Position current = parent[current_index];

                    current_index =
                        current.row * MAZE_COLS + current.col;
                }
            }
        }
        else
        {
            result.found = 0;
            result.length = 0;
        }
    }

    free(queue);
    free(parent);
    free(visited);

    return result;


}