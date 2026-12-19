#include <assert.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_OPS 2048
#define MAX_RANGES 65536
#define INF INT64_C(4000000000000000000)

typedef struct {
    int flip;       // 0: acc + x, 1: x - acc
    int64_t x;
    char cmp;       // 0, '<', or '>'
    int64_t y;
} Op;

Op ops[MAX_OPS];
int ops_len = 0;

typedef struct {
    int64_t lo;
    int64_t hi;
    uint64_t count;
} Range;

Range ranges[MAX_RANGES];
int ranges_len = 0;

Range next_ranges[MAX_RANGES];
int next_len = 0;

void parse(FILE *f) {
    char *line = NULL;
    size_t line_cap = 0;
    int64_t x, y;
    char cmp;

    while (getline(&line, &line_cap, f) > 0) {
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0') continue;
        assert(ops_len < MAX_OPS);

        if (sscanf(line, "acc = acc + %" SCNd64 " if acc %c %" SCNd64, &x, &cmp, &y) == 3) {
            ops[ops_len++] = (Op){0, x, cmp, y};
        } else if (sscanf(line, "acc = acc + %" SCNd64, &x) == 1) {
            ops[ops_len++] = (Op){0, x, 0, 0};
        } else if (sscanf(line, "acc = %" SCNd64 " - acc if acc %c %" SCNd64, &x, &cmp, &y) == 3) {
            ops[ops_len++] = (Op){1, x, cmp, y};
        } else if (sscanf(line, "acc = %" SCNd64 " - acc", &x) == 1) {
            ops[ops_len++] = (Op){1, x, 0, 0};
        } else {
            assert(0 && "unrecognized instruction");
        }
    }
    free(line);
}

int64_t solve_part1(void) {
    int64_t acc = 2026;
    for (int i = 0; i < ops_len; ++i) {
        Op op = ops[i];
        int cond = 1;
        if (op.cmp == '<') cond = (acc < op.y);
        else if (op.cmp == '>') cond = (acc > op.y);

        if (cond) {
            acc = op.flip ? (op.x - acc) : (acc + op.x);
        }
    }
    return acc;
}

void push_range(int64_t lo, int64_t hi, uint64_t count, int apply_op, Op op) {
    if (lo > hi || count == 0) return;
    assert(next_len < MAX_RANGES);

    if (apply_op) {
        if (op.flip) {
            int64_t new_lo = op.x - hi;
            int64_t new_hi = op.x - lo;
            lo = new_lo;
            hi = new_hi;
        } else {
            lo += op.x;
            hi += op.x;
        }
    }
    next_ranges[next_len++] = (Range){lo, hi, count};
}

int cmp_range(const void *a, const void *b) {
    const Range *ra = (const Range *)a;
    const Range *rb = (const Range *)b;
    if (ra->lo < rb->lo) return -1;
    if (ra->lo > rb->lo) return 1;
    if (ra->hi < rb->hi) return -1;
    if (ra->hi > rb->hi) return 1;
    return 0;
}

uint64_t solve_part2(void) {
    ranges_len = 0;
    ranges[ranges_len++] = (Range){-INF, INF, 1};

    for (int i = 0; i < ops_len; ++i) {
        Op op = ops[i];
        next_len = 0;

        for (int j = 0; j < ranges_len; ++j) {
            int64_t lo = ranges[j].lo;
            int64_t hi = ranges[j].hi;
            uint64_t cnt = ranges[j].count;

            if (op.cmp == 0) {
                push_range(lo, hi, cnt, 1, op);
            } else if (op.cmp == '<') {
                // Active part: [lo, min(hi, y - 1)]
                int64_t act_hi = (hi < op.y - 1) ? hi : (op.y - 1);
                push_range(lo, act_hi, cnt, 1, op);

                // Unchanged part: [max(lo, y), hi]
                int64_t pas_lo = (lo > op.y) ? lo : op.y;
                push_range(pas_lo, hi, cnt, 0, op);
            } else if (op.cmp == '>') {
                // Unchanged part: [lo, min(hi, y)]
                int64_t pas_hi = (hi < op.y) ? hi : op.y;
                push_range(lo, pas_hi, cnt, 0, op);

                // Active part: [max(lo, y + 1), hi]
                int64_t act_lo = (lo > op.y + 1) ? lo : (op.y + 1);
                push_range(act_lo, hi, cnt, 1, op);
            }
        }

        // Coalesce identical [lo, hi] output ranges to prevent exponential blowup
        qsort(next_ranges, (size_t)next_len, sizeof(Range), cmp_range);
        ranges_len = 0;
        for (int j = 0; j < next_len; ++j) {
            if (ranges_len > 0 &&
                ranges[ranges_len - 1].lo == next_ranges[j].lo &&
                ranges[ranges_len - 1].hi == next_ranges[j].hi) {
                ranges[ranges_len - 1].count += next_ranges[j].count;
            } else {
                assert(ranges_len < MAX_RANGES);
                ranges[ranges_len++] = next_ranges[j];
            }
        }
    }

    uint64_t total = 0;
    for (int i = 0; i < ranges_len; ++i) {
        if (ranges[i].lo <= 2026 && 2026 <= ranges[i].hi) {
            total += ranges[i].count;
        }
    }
    return total;
}

int main(void) {
    parse(stdin);

    printf("Part 1: %" PRId64 "\n", solve_part1());
    printf("Part 2: %" PRIu64 "\n", solve_part2());
    return 0;
}
