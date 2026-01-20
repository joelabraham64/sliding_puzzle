#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MOVES 1000 // Define a maximum number of moves for safety

// Define a structure to represent a board state
typedef struct {
    int *board; // The board configuration
    int g; // Cost from the start node
    int h; // Heuristic cost (Manhattan distance)
    int f; // Total cost f = g + h
    int zero_index; // Index of the zero (empty space)
    int parent_index; // Index of the parent node in the open list
} Node;

// Function prototypes
int is_solvable(int *board, int k);
int is_goal(int *board, int k);
int calculate_manhattan_distance(int *board, int k);
void generate_moves(Node *current, Node *open_list, int *open_size, int k);
void reconstruct_path(int *move, int *numberOfMoves, Node *nodes, int current_index);

// Main function
int main(int argc, char **argv) {
    FILE *fp_in, *fp_out;

    fp_in = fopen(argv[1], "r");
    if (fp_in == NULL) {
        printf("Could not open the input file.\n");
        return -1;
    }

    fp_out = fopen(argv[2], "w");
    if (fp_out == NULL) {
        printf("Could not open the output file.\n");
        return -1;
    }

    char *line = NULL;
    size_t lineBuffSize = 0;
    int k;

    getline(&line, &lineBuffSize, fp_in); // Ignore the first line in file, which is a comment
    fscanf(fp_in, "%d\n", &k); // Read size of the board
    getline(&line, &lineBuffSize, fp_in); // Ignore the second line in file, which is a comment

    int initial_board[k * k]; // Allocate memory for the initial board
    for (int i = 0; i < k * k; i++)
        fscanf(fp_in, "%d ", &initial_board[i]);

    fclose(fp_in);

    // Check if the puzzle is solvable
    if (!is_solvable(initial_board, k)) {
        fprintf(fp_out, "#moves\n");
        fprintf(fp_out, "no solution\n");
        fclose(fp_out);
        return 0;
    }

    // Initialize the open list and closed list for A* algorithm
    Node open_list[MAX_MOVES]; // Open list to hold possible states
    int open_size = 0;
    int closed[MAX_MOVES] = {0}; // Closed list to check visited states

    // Initialize the start node
    Node start_node;
    start_node.board = initial_board;
    start_node.g = 0;
    start_node.h = calculate_manhattan_distance(initial_board, k);
    start_node.f = start_node.g + start_node.h;
    start_node.zero_index = 0; // Find the zero index
    for (int i = 0; i < k * k; i++) {
        if (initial_board[i] == 0) {
            start_node.zero_index = i;
            break;
        }
    }
    start_node.parent_index = -1;
    open_list[open_size++] = start_node;

    // A* algorithm loop
    int found = 0;
    Node nodes[MAX_MOVES]; // To store all the nodes explored
    int nodes_count = 0;

    while (open_size > 0) {
        // Pop the node with the lowest f value from the open list
        Node current = open_list[--open_size];
        nodes[nodes_count++] = current;

        // Check if goal state
        if (is_goal(current.board, k)) {
            found = 1;
            break;
        }

        // Generate possible moves from the current state
        generate_moves(&current, open_list, &open_size, k);
    }

    // If a solution is found, reconstruct the path
    if (found) {
        fprintf(fp_out, "#moves\n");
        int moves[MAX_MOVES];
        int numberOfMoves = 0;
        reconstruct_path(moves, &numberOfMoves, nodes, nodes_count - 1);
        for (int i = 0; i < numberOfMoves; i++) {
            fprintf(fp_out, "%d ", moves[i]);
        }
        fprintf(fp_out, "\n");
    } else {
        fprintf(fp_out, "#moves\n");
        fprintf(fp_out, "no solution\n");
    }

    fclose(fp_out);

    return 0;
}

// Check if the puzzle is solvable
int is_solvable(int *board, int k) {
    int inversions = 0;
    for (int i = 0; i < k * k - 1; i++) {
        for (int j = i + 1; j < k * k; j++) {
            if (board[i] && board[j] && board[i] > board[j]) {
                inversions++;
            }
        }
    }
    if (k % 2 != 0) {
        return inversions % 2 == 0;
    } else {
        int row_from_bottom = k - (board[0] / k);
        return (row_from_bottom % 2 == 0) == (inversions % 2 != 0);
    }
}

// Check if the current board is the goal state
int is_goal(int *board, int k) {
    for (int i = 0; i < k * k - 1; i++) {
        if (board[i] != i + 1) {
            return 0;
        }
    }
    return board[k * k - 1] == 0;
}

// Calculate the Manhattan distance heuristic
int calculate_manhattan_distance(int *board, int k) {
    int distance = 0;
    for (int i = 0; i < k * k; i++) {
        if (board[i] != 0) {
            int target_x = (board[i] - 1) / k;
            int target_y = (board[i] - 1) % k;
            int current_x = i / k;
            int current_y = i % k;
            distance += abs(target_x - current_x) + abs(target_y - current_y);
        }
    }
    return distance;
}

// Generate all possible moves from the current state
void generate_moves(Node *current, Node *open_list, int *open_size, int k) {
    int x = current->zero_index / k;
    int y = current->zero_index % k;
    int new_positions[4][2] = {{x - 1, y}, {x + 1, y}, {x, y - 1}, {x, y + 1}};

    for (int i = 0; i < 4; i++) {
        int new_x = new_positions[i][0];
        int new_y = new_positions[i][1];

        if (new_x >= 0 && new_x < k && new_y >= 0 && new_y < k) {
            int new_zero_index = new_x * k + new_y;
            int *new_board = malloc(k * k * sizeof(int));
            memcpy(new_board, current->board, k * k * sizeof(int));
            new_board[current->zero_index] = new_board[new_zero_index];
            new_board[new_zero_index] = 0;

            Node new_node;
            new_node.board = new_board;
            new_node.g = current->g + 1;
            new_node.h = calculate_manhattan_distance(new_board, k);
            new_node.f = new_node.g + new_node.h;
            new_node.zero_index = new_zero_index;
            new_node.parent_index = *open_size;

            open_list[(*open_size)++] = new_node;
        }
    }
}

// Reconstruct the path to the solution
void reconstruct_path(int *move, int *numberOfMoves, Node *nodes, int current_index) {
    while (current_index != -1) {
        move[(*numberOfMoves)++] = current_index;
        current_index = nodes[current_index].parent_index;
    }
}
