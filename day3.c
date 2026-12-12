#include <assert.h>
#include <stdio.h>

char *grid[256] = {0};
int rows = 0;
int cols = 0;

void read_grid(FILE *f) {
    char *line = NULL;
    size_t line_size = 0;
    ssize_t n = 0;
    while ((n = getline(&line, &line_size, f)) != -1) {
        if (n <= 1) continue;
        
        assert(rows < 256);
        cols = n - 1;
        grid[rows++] = line;
        line = NULL;
    }
}

int is_tree(int row, int col) {
    return 0 <= row && row < rows && 0 <= col && col < cols && grid[row][col] == '#';
}

int squares_at(int row, int col) {
    int n = row < col ? row : col;
    int count = 0;
    for (int i = 1; i <= n; i++) {
        int is_square = is_tree(row, col - i) && is_tree(row - i, col) && is_tree(row - i, col - i);
        if (is_square) count++;
    }
    return count;
}

int rotated_squares_at(int row, int col) {
    int count = 0;
    for (int dr = 1; dr <= row; ++dr) {
        for (int dc = 0; dc <= col; ++dc) {
            int row_bottom_left = row - dr;
            int col_bottom_left = col - dc;

            int row_top_right = row - dc;
            int col_top_right = col + dr;

            int row_top_left = row - dr - dc;
            int col_top_left = col - dc + dr;

            int is_square = is_tree(row_bottom_left, col_bottom_left)
                && is_tree(row_top_right, col_top_right)
                && is_tree(row_top_left, col_top_left);

            if (is_square) count++;
        }
    }
    return count;
}

int main(void) {
    read_grid(stdin);

    int num_squares = 0;
    int num_rotated_squares = 0;
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            if (!is_tree(row, col)) continue;
            num_squares += squares_at(row, col);
            num_rotated_squares += rotated_squares_at(row, col);
        }
    }
    printf("Part 1: %d\n", num_squares);
    printf("Part 2: %d\n", num_rotated_squares);
    return 0;
}