#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum {
    OBSTACLE = 0,
    UP = 1,
    RIGHT = 2,
    DOWN = 4,
    LEFT = 8,
    UNKNOWN = 15,
} tile_t;

#define GRID_CAP 140 * 140
uint8_t grid[GRID_CAP] = {0};
int rows = 0;
int cols = 0;

char to_char(uint8_t tile) {
    switch (tile) {
        case UP | DOWN: return '|';
        case LEFT | RIGHT: return '-';
        case DOWN | RIGHT: return 'F';
        case DOWN | LEFT: return '7';
        case UP | RIGHT: return 'L';
        case UP | LEFT: return 'J';
        case OBSTACLE: return '#';
        case UNKNOWN: return '.';
    }
    return '.';
}

uint8_t to_tile(char c) {
    switch (c) {
        case '-': return LEFT | RIGHT;
        case '|': return UP | DOWN;
        case 'F': return DOWN | RIGHT;
        case 'L': return UP | RIGHT;
        case 'J': return UP | LEFT;
        case '7': return DOWN | LEFT;
        case '.': return UNKNOWN;
        case '#': return OBSTACLE;
    }
    return UNKNOWN;
}

void parse(FILE *f) {
    char *line = NULL;
    size_t line_cap = 0;
    int i_grid = 0;
    while (getline(&line, &line_cap, f) > 1) {
        int i;
        for (i = 0; line[i] != '\0' && line[i] != '\n'; ++i) {
            assert(i_grid < GRID_CAP);
            grid[i_grid++] = to_tile(line[i]);
        }
        cols = i;
        rows++;
    }
    free(line);
}

#define GRID_AT(r, c) grid[(r) * cols + (c)]
int dr[4] = {-1, 0, 1, 0};
int dc[4] = {0, -1, 0, 1};

void deduct(void) {
    int num_deducted = -1;
    while (num_deducted) {
        num_deducted = 0;

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (GRID_AT(r, c) != UNKNOWN) {
                    continue;
                }

                // Check confirmed neighbors first
                int num = 0;
                uint8_t candidate = 0;
                if (r > 0 && GRID_AT(r - 1, c) & DOWN && GRID_AT(r - 1, c) != UNKNOWN) {
                    candidate |= UP;
                    num++;
                }
                if (c > 0 && GRID_AT(r, c - 1) & RIGHT && GRID_AT(r, c - 1) != UNKNOWN) {
                    candidate |= LEFT;
                    num++;
                }
                if (r < rows - 1 && GRID_AT(r + 1, c) & UP && GRID_AT(r + 1, c) != UNKNOWN) {
                    candidate |= DOWN;
                    num++;
                }
                if (c < cols - 1 && GRID_AT(r, c + 1) & LEFT && GRID_AT(r, c + 1) != UNKNOWN) {
                    candidate |= RIGHT;
                    num++;
                }

                assert(num < 3);
                if (num == 2) {
                    GRID_AT(r, c) = candidate;
                    num_deducted++;
                    break;
                }

                // Check if unknown neighbors can uniquely deduct the tile
                if (r > 0 && GRID_AT(r - 1, c) == UNKNOWN) {
                    candidate |= UP;
                    num++;
                }
                if (c > 0 && GRID_AT(r, c - 1) == UNKNOWN) {
                    candidate |= LEFT;
                    num++;
                }
                if (r < rows - 1 && GRID_AT(r + 1, c) == UNKNOWN) {
                    candidate |= DOWN;
                    num++;
                }
                if (c < cols - 1 && GRID_AT(r, c + 1) == UNKNOWN) {
                    candidate |= RIGHT;
                    num++;
                }

                if (num == 2) {
                    GRID_AT(r, c) = candidate;
                    num_deducted++;
                    break;
                }
            }
        }
    }
}

void print_grid(void) {
    return;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            fputc(to_char(GRID_AT(r, c)), stdout);
        }
        fputc('\n', stdout);
    }
}

uint64_t compute_cost(void) {
    uint64_t sum = 0;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            uint8_t tile = GRID_AT(r, c);
            uint64_t base = 0;
            switch (tile) {
                case UP | DOWN: base = 2; break;
                case LEFT | RIGHT: base = 3; break;
                case DOWN | RIGHT: base = 5; break;
                case DOWN | LEFT: base = 7; break;
                case UP | RIGHT: base = 11; break;
                case UP | LEFT: base = 13; break;
                default: base = 0; break;
            }
            uint64_t factor = 1 + r + c * 1000;
            sum += base * factor;
        }
    }
    return sum;
}

uint8_t candidates[6] = {
    UP | DOWN,
    LEFT | RIGHT,
    DOWN | RIGHT,
    DOWN | LEFT,
    UP | RIGHT,
    UP | LEFT
};

#define BOOL(x) ((x) ? 1 : 0)

int is_violation(int r, int c) {
    uint8_t cur = GRID_AT(r, c);

    // Define the border as obstacles
    uint8_t up    = (r > 0)        ? GRID_AT(r - 1, c) : OBSTACLE;
    uint8_t down  = (r < rows - 1) ? GRID_AT(r + 1, c) : OBSTACLE;
    uint8_t left  = (c > 0)        ? GRID_AT(r, c - 1) : OBSTACLE;
    uint8_t right = (c < cols - 1) ? GRID_AT(r, c + 1) : OBSTACLE;

    int up_vio    = up    != UNKNOWN && !(BOOL(cur & UP)    == BOOL(up & DOWN));
    int down_vio  = down  != UNKNOWN && !(BOOL(cur & DOWN)  == BOOL(down & UP));
    int left_vio  = left  != UNKNOWN && !(BOOL(cur & LEFT)  == BOOL(left & RIGHT));
    int right_vio = right != UNKNOWN && !(BOOL(cur & RIGHT) == BOOL(right & LEFT));

    return up_vio || down_vio || left_vio || right_vio;;
}

unsigned char seen[GRID_CAP] = {0};
#define SEEN_AT(r, c) seen[(r) * cols + (c)]

void dfs_mark(int row, int col) {
    if (SEEN_AT(row, col)) {
        return;
    }
    SEEN_AT(row, col) = 1;

    if (GRID_AT(row, col) & UP) {
        dfs_mark(row - 1, col);
    }
    if (GRID_AT(row, col) & DOWN) {
        dfs_mark(row + 1, col);
    }
    if (GRID_AT(row, col) & LEFT) {
        dfs_mark(row, col - 1);
    }
    if (GRID_AT(row, col) & RIGHT) {
        dfs_mark(row, col + 1);
    }
}

void mark(void) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (GRID_AT(r, c) != OBSTACLE) {
                dfs_mark(r, c);
                return;
            }
        }
    }
}

int is_one_graph(void) {
    // clear the seen set
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            SEEN_AT(r, c) = 0;
        }
    }
    mark();

    // Every none obstacle tile must be marked
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (GRID_AT(r, c) != OBSTACLE && !SEEN_AT(r, c)) {
                return 0;
            }
        }
    }
    return 1;
}

typedef struct {
    int idx;
    uint8_t old_val;
} TrailEntry;

TrailEntry trail[GRID_CAP * 4];
int trail_top = 0;
int total_trace_cells = 0; // Total cells that are not OBSTACLE

static inline void set_cell(int idx, uint8_t val) {
    if (grid[idx] != val) {
        trail[trail_top++] = (TrailEntry){idx, grid[idx]};
        grid[idx] = val;
    }
}

static inline void undo_to(int saved_top) {
    while (trail_top > saved_top) {
        TrailEntry e = trail[--trail_top];
        grid[e.idx] = e.old_val;
    }
}

// Returns bitmask of valid candidates[0..5] for cell (r, c)
uint8_t valid_mask(int r, int c) {
    uint8_t up    = (r > 0)        ? GRID_AT(r - 1, c) : OBSTACLE;
    uint8_t down  = (r < rows - 1) ? GRID_AT(r + 1, c) : OBSTACLE;
    uint8_t left  = (c > 0)        ? GRID_AT(r, c - 1) : OBSTACLE;
    uint8_t right = (c < cols - 1) ? GRID_AT(r, c + 1) : OBSTACLE;

    uint8_t req = 0, forbid = 0;

    if (up != UNKNOWN)    { if (up & DOWN)   req |= UP;    else forbid |= UP; }
    if (down != UNKNOWN)  { if (down & UP)   req |= DOWN;  else forbid |= DOWN; }
    if (left != UNKNOWN)  { if (left & RIGHT)req |= LEFT;  else forbid |= LEFT; }
    if (right != UNKNOWN) { if (right & LEFT)req |= RIGHT; else forbid |= RIGHT; }

    uint8_t mask = 0;
    for (int i = 0; i < 6; ++i) {
        uint8_t cand = candidates[i];
        if ((cand & req) == req && (cand & forbid) == 0) {
            mask |= (1 << i);
        }
    }
    return mask;
}

// Check if placing a tile at (r, c) closed a cycle prematurely.
// Walk from (r, c) along resolved trace tiles; if we return to (r, c)
// before visiting all `total_trace_cells`, it's a disconnected subloop.
int closes_premature_loop(int sr, int sc) {
    int r = sr, c = sc;
    uint8_t cur = GRID_AT(r, c);
    // Pick one of the two outgoing directions to start walking
    uint8_t dir = (cur & UP) ? UP : (cur & DOWN) ? DOWN : LEFT;
    int steps = 0;

    while (1) {
        steps++;
        if (dir == UP)         { r--; dir = DOWN; }
        else if (dir == DOWN)  { r++; dir = UP; }
        else if (dir == LEFT)  { c--; dir = RIGHT; }
        else                   { c++; dir = LEFT; }

        if (r == sr && c == sc) {
            // Closed a loop! Valid ONLY if it covers every trace cell on the board.
            return steps != total_trace_cells;
        }

        uint8_t next = GRID_AT(r, c);
        if (next == UNKNOWN || next == OBSTACLE) {
            return 0; // Open chain, not a closed loop yet
        }
        // Exit direction is the other bit of `next`
        dir = next ^ dir;
    }
}

// Propagate forced cells and check for early subloops.
// Returns 1 if consistent, 0 if contradiction.
int propagate(int start_r, int start_c) {
    int q[GRID_CAP];
    uint8_t in_q[GRID_CAP] = {0};
    int head = 0, tail = 0;

    // Seed queue with the changed cell and its 4 neighbors
    int seeds[5][2] = {
        {start_r, start_c},
        {start_r - 1, start_c},
        {start_r + 1, start_c},
        {start_r, start_c - 1},
        {start_r, start_c + 1}
    };
    for (int s = 0; s < 5; ++s) {
        int nr = seeds[s][0], nc = seeds[s][1];
        if (nr >= 0 && nr < rows && nc >= 0 && nc < cols) {
            int idx = nr * cols + nc;
            if (!in_q[idx]) {
                in_q[idx] = 1;
                q[tail++] = idx;
            }
        }
    }

    while (head < tail) {
        int idx = q[head++];
        in_q[idx] = 0;
        int r = idx / cols, c = idx % cols;

        if (grid[idx] == OBSTACLE) continue;

        if (grid[idx] != UNKNOWN) {
            if (is_violation(r, c)) return 0;
            if (closes_premature_loop(r, c)) return 0;
            continue;
        }

        uint8_t mask = valid_mask(r, c);
        if (mask == 0) return 0; // Dead end: 0 valid tiles

        // Power of 2 => exactly 1 valid tile!
        if ((mask & (mask - 1)) == 0) {
            int choice = __builtin_ctz(mask);
            set_cell(idx, candidates[choice]);
            if (closes_premature_loop(r, c)) return 0;

            // Enqueue 4 neighbors
            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d], nc = c + dc[d];
                if (nr >= 0 && nr < rows && nc >= 0 && nc < cols) {
                    int nidx = nr * cols + nc;
                    if (!in_q[nidx]) {
                        in_q[nidx] = 1;
                        q[tail++] = nidx;
                    }
                }
            }
        }
    }
    return 1;
}

int solve(void) {
    // MRV: find the UNKNOWN cell with the fewest valid candidates (2..6)
    int best_idx = -1;
    int best_count = 7;
    uint8_t best_mask = 0;

    for (int idx = 0; idx < rows * cols; ++idx) {
        if (grid[idx] != UNKNOWN) continue;
        int r = idx / cols, c = idx % cols;
        uint8_t mask = valid_mask(r, c);
        int cnt = __builtin_popcount(mask);
        if (cnt == 0) return -1;
        if (cnt < best_count) {
            best_count = cnt;
            best_idx = idx;
            best_mask = mask;
            if (cnt == 2) break; // Can't do better than 2 without being forced
        }
    }

    // All cells assigned!
    if (best_idx == -1) {
        return is_one_graph() ? 0 : -1;
    }

    int r = best_idx / cols, c = best_idx % cols;
    for (int i = 0; i < 6; ++i) {
        if (!(best_mask & (1 << i))) continue;

        int saved = trail_top;
        set_cell(best_idx, candidates[i]);

        if (propagate(r, c) && solve() == 0) {
            return 0;
        }
        undo_to(saved);
    }

    return -1;
}

int main(void) {
    parse(stdin);
    deduct();
    printf("Part 1: %lu\n", compute_cost());

    for (int i = 0; i < rows * cols; ++i) {
        if (grid[i] != OBSTACLE) total_trace_cells++;
    }
    solve();
    printf("Part 2: %lu\n", compute_cost());
    return 0;
}
