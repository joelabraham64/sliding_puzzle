#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

#define MAX 100
#define MAX_QUEUE 1000000

const int moves[4][2] = {
    {-1, 0}, // Up
    {1, 0},  // Down
    {0, -1}, // Left
    {0, 1}   // Right
};

// Function to swap two integers
void exchange(int *x, int *y) {
    int temp = *x;
    *x = *y;
    *y = temp;
}

// Struct to represent the state of the board
typedef struct State {
    int *grid;
    int size;
    int empty_pos;
    int depth;
    struct State *parent;
    int move;
} State;

// Function to check if the puzzle is solvable
bool is_puzzle_solvable(int *grid, int size) {
    int inversions = 0;
    int total_elements = size * size;
    
    // Count inversions
    for (int i = 0; i < total_elements - 1; i++) {
        for (int j = i + 1; j < total_elements; j++) {
            if (grid[i] != 0 && grid[j] != 0 && grid[i] > grid[j]) {
                inversions++;
            }
        }
    }

    if (size % 2 != 0) {
        return (inversions % 2 == 0);
    } else {
        int blank_row = 0;
        for (int i = 0; i < total_elements; i++) {
            if (grid[i] == 0) {
                blank_row = i / size;
                break;
            }
        }
        bool is_blank_on_even_row_from_bottom = ((size - blank_row) % 2 == 0);
        return (is_blank_on_even_row_from_bottom) ? (inversions % 2 != 0) : (inversions % 2 == 0);
    }
}

// Function to check if the position is within bounds
bool is_position_valid(int x, int y, int size) {
    return (x >= 0 && x < size) && (y >= 0 && y < size);
}

// Function to create a new state
State* create_new_state(const int *grid, int size, int empty_pos, int depth, State *parent, int move) {
    State *state = (State*)malloc(sizeof(State));
    if (state == NULL) {
        return NULL;
    }

    state->grid = (int*)malloc(size * sizeof(int));
    if (state->grid == NULL) {
        free(state);
        return NULL;
    }
    memcpy(state->grid, grid, size * sizeof(int));

    state->size = size;
    state->empty_pos = empty_pos;
    state->depth = depth;
    state->parent = parent;
    state->move = move;

    return state;
}

// Function to free a State
void free_state(State *state) {
    if (state) {
        free(state->grid);
        free(state);
    }
}

// Function to compare two grids
bool grids_equal(int *grid1, int *grid2, int size) {
    for (int i = 0; i < size; i++) {
        if (grid1[i] != grid2[i]) {
            return false;
        }
    }
    return true;
}

// MinHeap data structure
typedef struct {
    State **array;
    int capacity;
    int size;
} MinHeap;

// Function to create a MinHeap
MinHeap* create_heap(int capacity) {
    MinHeap *heap = (MinHeap*)malloc(sizeof(MinHeap));
    heap->capacity = capacity;
    heap->size = 0;
    heap->array = (State**)malloc(capacity * sizeof(State*));
    return heap;
}

// Function to maintain heap property from bottom to top
void heapify_up(MinHeap *heap, int idx) {
    int parent = (idx - 1) / 2;
    while (idx > 0 && heap->array[parent]->depth > heap->array[idx]->depth) {
        State *temp = heap->array[parent];
        heap->array[parent] = heap->array[idx];
        heap->array[idx] = temp;
        idx = parent;
        parent = (idx - 1) / 2;
    }
}

// Function to insert a state into the heap
void insert_heap(MinHeap *heap, State *state) {
    if (heap->size >= heap->capacity) {
        return;
    }
    heap->array[heap->size++] = state;
    heapify_up(heap, heap->size - 1);
}

// Function to extract the minimum state from the heap
State* extract_min_heap(MinHeap *heap) {
    if (heap->size <= 0) return NULL;
    State *min_state = heap->array[0];
    heap->array[0] = heap->array[--heap->size];
    int idx = 0;
    while (true) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int smallest = idx;
        if (left < heap->size && heap->array[left]->depth < heap->array[smallest]->depth) {
            smallest = left;
        }
        if (right < heap->size && heap->array[right]->depth < heap->array[smallest]->depth) {
            smallest = right;
        }
        if (smallest != idx) {
            State *temp = heap->array[idx];
            heap->array[idx] = heap->array[smallest];
            heap->array[smallest] = temp;
            idx = smallest;
        } else {
            break;
        }
    }
    return min_state;
}

// Function to check if the heap is empty
bool is_heap_empty(MinHeap *heap) {
    return heap->size == 0;
}

// Function to free the heap memory
void free_heap(MinHeap *heap) {
    free(heap->array);
    free(heap);
}

// Function to solve the puzzle using A* algorithm with a priority queue
State* solve_puzzle(int *initial_grid, int size) {
    int grid_size = size * size;
    int empty_pos = 0;
    for (int i = 0; i < grid_size; i++) {
        if (initial_grid[i] == 0) {
            empty_pos = i;
            break;
        }
    }
    State *initial_state = create_new_state(initial_grid, grid_size, empty_pos, 0, NULL, -1);
    MinHeap *heap = create_heap(MAX_QUEUE);
    insert_heap(heap, initial_state);
    bool *visited = (bool*)calloc(1 << 20, sizeof(bool));
    while (!is_heap_empty(heap)) {
        State *current = extract_min_heap(heap);
        bool goal = true;
        for (int i = 0; i < grid_size - 1; i++) {
            if (current->grid[i] != i + 1) {
                goal = false;
                break;
            }
        }
        if (goal && current->grid[grid_size - 1] == 0) {
            free_heap(heap);
            free(visited);
            return current;
        }
        int empty_x = current->empty_pos / size;
        int empty_y = current->empty_pos % size;
        for (int i = 0; i < 4; i++) {
            int new_x = empty_x + moves[i][0];
            int new_y = empty_y + moves[i][1];

            if (is_position_valid(new_x, new_y, size)) {
                int new_empty_pos = new_x * size + new_y;
                State *next_state = create_new_state(current->grid, grid_size, new_empty_pos, current->depth + 1, current, current->grid[new_empty_pos]);
                exchange(&next_state->grid[current->empty_pos], &next_state->grid[new_empty_pos]);
                int hash = 0;
                for (int j = 0; j < grid_size; j++) {
                    hash = hash * 31 + next_state->grid[j];
                }
                hash &= ((1 << 20) - 1);

                if (!visited[hash]) {
                    visited[hash] = true;
                    insert_heap(heap, next_state);
                } else {
                    free(next_state->grid);
                    free(next_state);
                }
            }
        }
    }

    free_heap(heap);
    free(visited);
    return NULL;
}

// Function to reconstruct and print the solution path
void print_solution(State *state, FILE *output) {
    if (state == NULL) return;
    print_solution(state->parent, output);
    if (state->move != -1) {
        fprintf(output, "%d ", state->move);
    }
}

// Main function
int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input file> <output file>\n", argv[0]);
        return -1;
    }

    FILE *input = fopen(argv[1], "r");
    if (input == NULL) {
        fprintf(stderr, "Could not open input file.\n");
        return -1;
    }

    FILE *output = fopen(argv[2], "w");
    if (output == NULL) {
        fprintf(stderr, "Could not open output file.\n");
        fclose(input);
        return -1;
    }

    char *line = NULL;
    size_t buffer_size = 0;
    int size;

    getline(&line, &buffer_size, input); // Ignore the first comment line
    fscanf(input, "%d\n", &size); // Read the size of the board
    getline(&line, &buffer_size, input); // Ignore the second comment line

    int initial_grid[size * size];
    for (int i = 0; i < size * size; i++) {
        fscanf(input, "%d", &initial_grid[i]);
    }
    fclose(input);

    if (!is_puzzle_solvable(initial_grid, size)) {
        fprintf(output, "#moves\nno solution\n");
    } else {
        State *solution = solve_puzzle(initial_grid, size);
        fprintf(output, "#moves\n");
        print_solution(solution, output);
        free_state(solution);
    }

    fclose(output);
    free(line);

    return 0;
}
