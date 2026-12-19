#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_REGIONS 32
#define MAX_H 128
#define MAX_W 128
#define MAX_BOTS 12
#define MAX_QUEUE (MAX_H * MAX_W)

#define HASH_CAP 2097152
#define HEAP_CAP 2097152

typedef struct {
    int h, w;
    char grid[MAX_H][MAX_W];
    int n_bots;
    int bot_r[MAX_BOTS], bot_c[MAX_BOTS];
    int n_shelters;
    int sh_r[MAX_BOTS], sh_c[MAX_BOTS];
} Region;

Region regions[MAX_REGIONS];
int regions_len = 0;

int dist_to_sh[MAX_BOTS][MAX_H][MAX_W];
int nearest_sh[MAX_H][MAX_W];

typedef struct {
    uint16_t pos[MAX_BOTS];
    int g;
    int f;
} State;

uint64_t vis_keys[HASH_CAP];
int vis_g[HASH_CAP];
uint8_t vis_used[HASH_CAP];

State heap[HEAP_CAP];
int heap_len = 0;

const int DR[4] = {-1, 1, 0, 0};
const int DC[4] = {0, 0, -1, 1};

void parse(FILE *f) {
    char *line = NULL;
    size_t line_cap = 0;
    ssize_t len;

    Region *cur = NULL;
    while ((len = getline(&line, &line_cap, f)) > 0) {
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) {
            cur = NULL;
            continue;
        }
        if (cur == NULL) {
            assert(regions_len < MAX_REGIONS);
            cur = &regions[regions_len++];
            memset(cur, 0, sizeof(*cur));
            cur->w = (int)len;
        }
        assert(cur->h < MAX_H);
        assert((int)len < MAX_W);
        int r = cur->h++;
        for (int c = 0; c < len; ++c) {
            cur->grid[r][c] = line[c];
            if (line[c] == '@') {
                assert(cur->n_bots < MAX_BOTS);
                cur->bot_r[cur->n_bots] = r;
                cur->bot_c[cur->n_bots] = c;
                cur->n_bots++;
            } else if (line[c] == 'S') {
                assert(cur->n_shelters < MAX_BOTS);
                cur->sh_r[cur->n_shelters] = r;
                cur->sh_c[cur->n_shelters] = c;
                cur->n_shelters++;
            }
        }
    }
    free(line);
}

void compute_distances(const Region *reg) {
    int qr[MAX_QUEUE], qc[MAX_QUEUE];

    for (int r = 0; r < reg->h; ++r) {
        for (int c = 0; c < reg->w; ++c) {
            nearest_sh[r][c] = INT_MAX / 4;
        }
    }

    for (int s = 0; s < reg->n_shelters; ++s) {
        for (int r = 0; r < reg->h; ++r) {
            for (int c = 0; c < reg->w; ++c) {
                dist_to_sh[s][r][c] = INT_MAX / 4;
            }
        }
        int head = 0, tail = 0;
        int sr = reg->sh_r[s], sc = reg->sh_c[s];
        dist_to_sh[s][sr][sc] = 0;
        qr[tail] = sr;
        qc[tail] = sc;
        tail++;

        while (head < tail) {
            int r = qr[head], c = qc[head];
            head++;
            int d = dist_to_sh[s][r][c];
            if (d < nearest_sh[r][c]) {
                nearest_sh[r][c] = d;
            }
            for (int dir = 0; dir < 4; ++dir) {
                int nr = r + DR[dir], nc = c + DC[dir];
                if (nr < 0 || nr >= reg->h || nc < 0 || nc >= reg->w) continue;
                if (reg->grid[nr][nc] == '#') continue;
                if (dist_to_sh[s][nr][nc] > d + 1) {
                    dist_to_sh[s][nr][nc] = d + 1;
                    qr[tail] = nr;
                    qc[tail] = nc;
                    tail++;
                }
            }
        }
    }
}

int64_t solve_part1_region(const Region *reg) {
    int n = reg->n_bots;
    assert(n == reg->n_shelters);
    int total_masks = 1 << n;
    int dp[1 << MAX_BOTS];

    for (int m = 0; m < total_masks; ++m) {
        dp[m] = INT_MAX / 4;
    }
    dp[0] = 0;

    for (int m = 0; m < total_masks; ++m) {
        if (dp[m] >= INT_MAX / 4) continue;
        int bot = __builtin_popcount((unsigned int)m);
        if (bot >= n) continue;
        int br = reg->bot_r[bot], bc = reg->bot_c[bot];
        for (int s = 0; s < n; ++s) {
            if (m & (1 << s)) continue;
            int cost = dist_to_sh[s][br][bc];
            if (cost < INT_MAX / 4 && dp[m] + cost < dp[m | (1 << s)]) {
                dp[m | (1 << s)] = dp[m] + cost;
            }
        }
    }
    return dp[total_masks - 1];
}

uint64_t hash_state(const uint16_t *pos, int n) {
    uint64_t h = 14695981039346656037ULL;
    for (int i = 0; i < n; ++i) {
        h ^= pos[i];
        h *= 1099511628211ULL;
    }
    return h;
}

int vis_lookup_or_insert(uint64_t key, int g) {
    uint64_t idx = key & (HASH_CAP - 1);
    while (vis_used[idx]) {
        if (vis_keys[idx] == key) {
            if (g < vis_g[idx]) {
                vis_g[idx] = g;
                return 1;
            }
            return 0;
        }
        idx = (idx + 1) & (HASH_CAP - 1);
    }
    vis_used[idx] = 1;
    vis_keys[idx] = key;
    vis_g[idx] = g;
    return 1;
}

void heap_push(State s) {
    assert(heap_len < HEAP_CAP);
    int i = heap_len++;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (heap[p].f <= s.f) break;
        heap[i] = heap[p];
        i = p;
    }
    heap[i] = s;
}

State heap_pop(void) {
    State top = heap[0];
    State last = heap[--heap_len];
    int i = 0;
    while (i * 2 + 1 < heap_len) {
        int l = i * 2 + 1;
        int r = l + 1;
        int best = (r < heap_len && heap[r].f < heap[l].f) ? r : l;
        if (last.f <= heap[best].f) break;
        heap[i] = heap[best];
        i = best;
    }
    if (heap_len > 0) {
        heap[i] = last;
    }
    return top;
}

void sort_pos(uint16_t *pos, int n) {
    for (int i = 1; i < n; ++i) {
        uint16_t v = pos[i];
        int j = i - 1;
        while (j >= 0 && pos[j] > v) {
            pos[j + 1] = pos[j];
            j--;
        }
        pos[j + 1] = v;
    }
}

int heuristic(const Region *reg, const uint16_t *pos, int n) {
    int max_d = 0;
    for (int i = 0; i < n; ++i) {
        int r = pos[i] / reg->w;
        int c = pos[i] % reg->w;
        int d = nearest_sh[r][c];
        if (d > max_d) max_d = d;
    }
    return max_d;
}

int64_t solve_part2_region(const Region *reg) {
    int n = reg->n_bots;
    memset(vis_used, 0, sizeof(vis_used));
    heap_len = 0;

    State start;
    memset(&start, 0, sizeof(start));
    for (int i = 0; i < n; ++i) {
        start.pos[i] = (uint16_t)(reg->bot_r[i] * reg->w + reg->bot_c[i]);
    }
    sort_pos(start.pos, n);
    start.g = 0;
    start.f = heuristic(reg, start.pos, n);

    vis_lookup_or_insert(hash_state(start.pos, n), 0);
    heap_push(start);

    while (heap_len > 0) {
        State cur = heap_pop();
        int h_val = heuristic(reg, cur.pos, n);
        if (h_val == 0) {
            return cur.g;
        }

        for (int dir = 0; dir < 4; ++dir) {
            State next;
            memset(&next, 0, sizeof(next));
            memcpy(next.pos, cur.pos, sizeof(uint16_t) * n);

            // Process front-to-back along movement direction so trailing bots can follow
            int start_i = (dir == 0 || dir == 2) ? 0 : n - 1;
            int end_i = (dir == 0 || dir == 2) ? n : -1;
            int step_i = (dir == 0 || dir == 2) ? 1 : -1;

            int moved = 0;
            for (int i = start_i; i != end_i; i += step_i) {
                int r = next.pos[i] / reg->w;
                int c = next.pos[i] % reg->w;
                int nr = r + DR[dir];
                int nc = c + DC[dir];
                if (nr < 0 || nr >= reg->h || nc < 0 || nc >= reg->w) continue;
                if (reg->grid[nr][nc] == '#') continue;

                uint16_t target = (uint16_t)(nr * reg->w + nc);
                int blocked = 0;
                for (int j = 0; j < n; ++j) {
                    if (i != j && next.pos[j] == target) {
                        blocked = 1;
                        break;
                    }
                }
                if (!blocked) {
                    next.pos[i] = target;
                    moved = 1;
                }
            }

            if (!moved) continue;
            sort_pos(next.pos, n);

            int nh = heuristic(reg, next.pos, n);
            if (nh >= INT_MAX / 4) continue;

            next.g = cur.g + 1;
            next.f = next.g + nh;
            uint64_t key = hash_state(next.pos, n);
            if (vis_lookup_or_insert(key, next.g)) {
                heap_push(next);
            }
        }
    }
    return -1;
}

int main(void) {
    parse(stdin);

    int64_t part1 = 1;
    int64_t part2 = 1;

    for (int i = 0; i < regions_len; ++i) {
        compute_distances(&regions[i]);
        part1 *= solve_part1_region(&regions[i]);
        part2 *= solve_part2_region(&regions[i]);
    }

    printf("Part 1: %ld\n", part1);
    printf("Part 2: %ld\n", part2);
    return 0;
}
