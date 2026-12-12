#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int pos[256] = {0};
int counts[6] = {0};

void build_pos_table(void) {
    pos['r'] = 0;
    pos['o'] = 1;
    pos['y'] = 2;
    pos['g'] = 3;
    pos['b'] = 4;
    pos['v'] = 5;
}

int to_index(char inst) {
    return pos[inst];
}

int steps(unsigned char src, unsigned char dest) {
    return (dest + 6 - src - 1) % 6 + 1;
}

int main(void) {
    build_pos_table();

    char *prog = NULL;
    size_t prog_size = 0;
    ssize_t n = getline(&prog, &prog_size, stdin) - 1;   // Remove the delimiter
    assert(n > 0);

    int dist = 0;
    int curr = 0;
    for (int i = 0; i < n; ++i) {
        int next = to_index(prog[i]);
        dist += steps(curr, next);
        curr = next;
        counts[curr]++;
    }
    printf("Part 1: %d\n", dist);
    
    counts[0]++;    // Include the starting position
    int max_dist = 0;
    int prev = 12;
    for (int i = 6; i > 0; --i) {
        if (counts[i % 6] == 0) continue;

        max_dist += 6 - (prev - i);
        prev = i;

        max_dist += 6 * (counts[i % 6] - 1);
    }
    printf("Part 2: %d\n", max_dist);

    free(prog);
    return 0;
}