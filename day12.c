#include <assert.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ROOMS 128
#define MAX_N 32
#define INF INT64_C(4000000000000000000)

enum {
    DOOR_TOP = 0,
    DOOR_BOTTOM = 1,
    DOOR_LEFT = 2,
    DOOR_RIGHT = 3
};

typedef struct {
    char name;
    int n;
    char rec[MAX_N][MAX_N];
    char mun[MAX_N][MAX_N];
} Room;

Room rooms[MAX_ROOMS];
int rooms_len = 0;
int char_to_room[256];

int64_t dist_cur[MAX_ROOMS][4][4];
int64_t dist_next[MAX_ROOMS][4][4];

const int DR[4] = {-1, 1, 0, 0};
const int DC[4] = {0, 0, -1, 1};
const int OPP[4] = {DOOR_BOTTOM, DOOR_TOP, DOOR_RIGHT, DOOR_LEFT};

int get_room(char name) {
    unsigned char idx = (unsigned char)name;
    if (char_to_room[idx] != -1) {
        return char_to_room[idx];
    }
    assert(rooms_len < MAX_ROOMS);
    int id = rooms_len++;
    memset(&rooms[id], 0, sizeof(rooms[id]));
    rooms[id].name = name;
    char_to_room[idx] = id;
    return id;
}

void parse(FILE *f) {
    memset(char_to_room, -1, sizeof(char_to_room));

    char *line = NULL;
    size_t line_cap = 0;
    ssize_t len;

    Room *cur = NULL;
    int row = 0;
    int section = 0; // 0: header, 1: recursive grid, 2: mundane grid

    while ((len = getline(&line, &line_cap, f)) > 0) {
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) {
            continue;
        }

        char name = 0;
        if (sscanf(line, "Room \"%c\":", &name) == 1) {
            int id = get_room(name);
            cur = &rooms[id];
            section = 1;
            row = 0;
            continue;
        }

        assert(cur != NULL);
        if (section == 1) {
            if (row == 0) {
                cur->n = (int)len;
                assert(cur->n < MAX_N);
            }
            assert((int)len == cur->n);
            assert(row < MAX_N);
            memcpy(cur->rec[row], line, (size_t)cur->n);
            row++;
            if (row == cur->n) {
                section = 2;
                row = 0;
            }
        } else if (section == 2) {
            assert((int)len == cur->n);
            assert(row < MAX_N);
            memcpy(cur->mun[row], line, (size_t)cur->n);
            row++;
            if (row == cur->n) {
                cur = NULL;
                section = 0;
                row = 0;
            }
        }
    }
    free(line);
}

void door_coord(int n, int door, int *r, int *c) {
    int mid = n / 2;
    if (door == DOOR_TOP) { *r = 0; *c = mid; }
    else if (door == DOOR_BOTTOM) { *r = n - 1; *c = mid; }
    else if (door == DOOR_LEFT) { *r = mid; *c = 0; }
    else { *r = mid; *c = n - 1; }
}

void compute_level0(void) {
    int qr[MAX_N * MAX_N], qc[MAX_N * MAX_N];
    int d[MAX_N][MAX_N];

    for (int id = 0; id < rooms_len; ++id) {
        const Room *room = &rooms[id];
        int n = room->n;
        assert(n > 0);

        for (int src = 0; src < 4; ++src) {
            for (int dst = 0; dst < 4; ++dst) {
                dist_cur[id][src][dst] = INF;
            }

            int sr, sc;
            door_coord(n, src, &sr, &sc);
            if (room->mun[sr][sc] == '#') continue;

            for (int r = 0; r < n; ++r) {
                for (int c = 0; c < n; ++c) {
                    d[r][c] = -1;
                }
            }

            int head = 0, tail = 0;
            d[sr][sc] = 0;
            qr[tail] = sr;
            qc[tail] = sc;
            tail++;

            while (head < tail) {
                int r = qr[head], c = qc[head];
                head++;
                for (int dir = 0; dir < 4; ++dir) {
                    int nr = r + DR[dir], nc = c + DC[dir];
                    if (nr < 0 || nr >= n || nc < 0 || nc >= n) continue;
                    if (room->mun[nr][nc] == '#' || d[nr][nc] != -1) continue;
                    d[nr][nc] = d[r][c] + 1;
                    qr[tail] = nr;
                    qc[tail] = nc;
                    tail++;
                }
            }

            for (int dst = 0; dst < 4; ++dst) {
                int tr, tc;
                door_coord(n, dst, &tr, &tc);
                if (d[tr][tc] != -1) {
                    dist_cur[id][src][dst] = d[tr][tc];
                }
            }
        }
    }
}

void expand_one_level(void) {
    int64_t best[MAX_N][MAX_N][4];
    uint8_t vis[MAX_N][MAX_N][4];

    for (int id = 0; id < rooms_len; ++id) {
        const Room *room = &rooms[id];
        int n = room->n;

        for (int src = 0; src < 4; ++src) {
            for (int r = 0; r < n; ++r) {
                for (int c = 0; c < n; ++c) {
                    for (int p = 0; p < 4; ++p) {
                        best[r][c][p] = INF;
                        vis[r][c][p] = 0;
                    }
                }
            }

            int sr, sc;
            door_coord(n, src, &sr, &sc);
            best[sr][sc][src] = 0;

            int total_nodes = n * n * 4;
            for (int step = 0; step < total_nodes; ++step) {
                int br = -1, bc = -1, bp = -1;
                int64_t bd = INF;

                for (int r = 0; r < n; ++r) {
                    for (int c = 0; c < n; ++c) {
                        for (int p = 0; p < 4; ++p) {
                            if (!vis[r][c][p] && best[r][c][p] < bd) {
                                bd = best[r][c][p];
                                br = r;
                                bc = c;
                                bp = p;
                            }
                        }
                    }
                }
                if (br == -1) break;
                vis[br][bc][bp] = 1;

                char sub_ch = room->rec[br][bc];
                int sub_id = char_to_room[(unsigned char)sub_ch];
                assert(sub_id != -1);

                // Traverse through current sub-room from port bp to exit port ep
                for (int ep = 0; ep < 4; ++ep) {
                    int64_t w = dist_cur[sub_id][bp][ep];
                    if (w >= INF) continue;
                    if (bd + w < best[br][bc][ep]) {
                        best[br][bc][ep] = bd + w;
                    }
                }

                // Step across port bp into adjacent sub-room (+1 step)
                int nr = br + DR[bp];
                int nc = bc + DC[bp];
                if (nr >= 0 && nr < n && nc >= 0 && nc < n) {
                    int np = OPP[bp];
                    if (bd + 1 < best[nr][nc][np]) {
                        best[nr][nc][np] = bd + 1;
                    }
                }
            }

            for (int dst = 0; dst < 4; ++dst) {
                int tr, tc;
                door_coord(n, dst, &tr, &tc);
                dist_next[id][src][dst] = best[tr][tc][dst];
            }
        }
    }

    memcpy(dist_cur, dist_next, sizeof(dist_cur));
}

int64_t solve_part1(void) {
    compute_level0();

    // Start with recursive deployment of T + 8 recursive expansions = 9 levels total
    for (int level = 1; level <= 9; ++level) {
        expand_one_level();
    }

    int t_id = char_to_room[(unsigned char)'T'];
    assert(t_id != -1);
    return dist_cur[t_id][DOOR_LEFT][DOOR_RIGHT];
}

int main(void) {
    parse(stdin);

    printf("Part 1: %" PRId64 "\n", solve_part1());
    return 0;
}
