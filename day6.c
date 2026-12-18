#include <assert.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NODE_CAP 2048

struct {
    unsigned char n;
    int neighbors[4];
} graph[NODE_CAP];

#define NEIGHBORS_COUNT(x) graph[x].n
#define NEIGHBORS(x) graph[x].neighbors

int grid[NODE_CAP] = {0};
int grid_size = 0;

unsigned char in_grid[NODE_CAP] = {0};

#define GRID_AT(r, c) grid[(r) * grid_size + (c)]

struct {
    int row;
    int col;
} grid_coord_map[NODE_CAP] = {0};

void add_edge_uni(int src, int dest) {
    assert(NEIGHBORS_COUNT(src) < 4);
    NEIGHBORS(src)[NEIGHBORS_COUNT(src)++] = dest;
}

void add_edge_bi(int a, int b) {
    add_edge_uni(a, b);
    add_edge_uni(b, a);
}

void parse_graph(FILE* f) {
    regex_t reg;
    assert(!regcomp(&reg, "[0-9]+", REG_EXTENDED));
    
    char *line = NULL;
    size_t line_cap = 0;
    while (getline(&line, &line_cap, f) != -1) {
        regmatch_t match;
        const char *cursor = line;
        assert(regexec(&reg, cursor, 1, &match, 0) == 0);

        int src = atoi(cursor + match.rm_so);
        assert(src < NODE_CAP);
        cursor += match.rm_eo;

        while (regexec(&reg, cursor, 1, &match, 0) == 0) {
            int dest = atoi(cursor + match.rm_so);
            assert(dest < NODE_CAP);
            cursor += match.rm_eo;

            add_edge_bi(src, dest);
        }
    }
    free(line);
    regfree(&reg);
}

void set_grid_size_from_graph(void) {
    int edge_count = 0;
    for (int i = 0; i < NODE_CAP; ++i) {
        if (NEIGHBORS_COUNT(i) == 3) {
            edge_count++;
        }
    }
    grid_size = edge_count / 4 + 2;
}

void set_first_grid_row(void) {
    int corner = -1;
    for (int i = 0; i < NODE_CAP; ++i) {
        if (NEIGHBORS_COUNT(i) == 2) {
            corner = i;
            break;
        }
    }
    assert(corner >= 1);

    GRID_AT(0, 0) = corner;
    in_grid[corner] = 1;
    GRID_AT(0, 1) = NEIGHBORS(corner)[0];
    in_grid[GRID_AT(0, 1)] = 1;

    for (int col = 1; col < grid_size - 1; ++col) {
        int prev = GRID_AT(0, col);
        int required_n = col == (grid_size - 2) ? 2 : 3;
        
        for (int i = 0; i < NEIGHBORS_COUNT(prev); ++i) {
            int candidate = NEIGHBORS(prev)[i];

            if (NEIGHBORS_COUNT(candidate) == required_n && !in_grid[candidate]) {
                GRID_AT(0, col + 1) = candidate;
                in_grid[candidate] = 1;
                break;
            }
        }
    }
}

void set_other_grid_rows(void) {
    for (int row = 1; row < grid_size; ++row) {
        for (int col = 0; col < grid_size; ++col) {
            int above = GRID_AT(row - 1, col);
            for (int i = 0; i < NEIGHBORS_COUNT(above); ++i) {
                int candidate = NEIGHBORS(above)[i];

                if (in_grid[candidate]) {
                    continue;
                }

                GRID_AT(row, col) = candidate;
                in_grid[candidate] = 1;
            }
        }
    }
}

void build_coord_map(void) {
    for (int row = 0; row < grid_size; ++row) {
        for (int col = 0; col < grid_size; ++col) {
            grid_coord_map[GRID_AT(row, col)].row = row;
            grid_coord_map[GRID_AT(row, col)].col = col;
        }
    }
}

void build_grid(void) {
    set_grid_size_from_graph();
    set_first_grid_row();
    set_other_grid_rows();
    build_coord_map();
}

int get_center_from_grid(void) {
    return GRID_AT(grid_size / 2, grid_size / 2);
}

void get_modified_2026_coords(int* row, int* col) {
    // 1 at 47, 30
    // 2 at 29, 59
    // 3 at 56, 35
    // 1->2 is -18, 29
    // 1->3 is   9,  5
    // det = -18*5 - 9*29 = -90 - 261 = -351 < 0

    // Extract the coordinates of the special nodes
    int r1 = grid_coord_map[1].row;
    int c1 = grid_coord_map[1].col;
    int r2 = grid_coord_map[2].row;
    int c2 = grid_coord_map[2].col;
    int r3 = grid_coord_map[3].row;
    int c3 = grid_coord_map[3].col;

    // Determine if the grid needs to be transposed
    // Compare the spin via the determinant
    int r12 = r2 - r1;
    int c12 = c2 - c1;
    int r13 = r3 - r1;
    int c13 = c3 - c1;
    int det = r12 * c13 - r13 * c12;
    int is_transposed = det > 0;

    if (is_transposed) {
        int temp = r12;
        r12 = c12;
        c12 = temp;

        temp = r1;
        r1 = c1;
        c1 = r1;
    }

    // Check how often a +90° rotation must be applied to get
    // the right orientation. The fix point is located at (0, 0)
    int num_rot = -1;
    for (int n = 0; n < 3; ++n) {
        if (r12 == -18 && c12 == 29) {
            num_rot = n + 4 * (is_transposed ? 1 : 0);
            break;
        }

        int temp = r12;
        r12 = c12;
        c12 = -temp;

        temp = r1;
        r1 = c1;
        c1 = -temp;
    }
    assert(num_rot != -1);

    // Compute the tranlation offset
    int dr = 47 - r1;
    int dc = 30 - c1;

    // Apply the transformation to the coordinates of node 2026
    int r = grid_coord_map[2026].row;
    int c = grid_coord_map[2026].col;
    if (is_transposed) {
        int temp = r;
        r = c;
        c = r;
    }
    for (int i = 0; i < num_rot; ++i) {
        int temp = r;
        r = c;
        c = -temp;
    }
    r += dr;
    c += dc;
    *row = r;
    *col = c;
}

int main(void) {
    parse_graph(stdin);
    build_grid();

    printf("Part 1: %d\n", get_center_from_grid());
    int row, col;
    get_modified_2026_coords(&row, &col);
    printf("Part 2: %d,%d\n", row, col);
    return 0;
}
