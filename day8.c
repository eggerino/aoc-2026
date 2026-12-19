#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
    seed_len = 4
    i | 0   1   2   3   4   5   6   7   8   9   10  11  12  13
    n |               | 1 |   2   |     3     |       4       |
    e |                 1   2   3   4   5   6   7   8   9   10

    n | 0   1   2   3   4   5   6
    -------------------------------
    e | 0   1   3   6   10  15  21

    e = f(n) = n * (n+1) / 2
    n = g(e) = (sqrt(1+ 8*e) - 1)/ 2
*/

uint64_t f(uint64_t n) {
    return n * (n + 1) / 2;
}

uint64_t g(uint64_t e) {
    double result = (sqrt(1.0 + 8.0 * e) - 1.0) / 2.0;
    return (uint64_t)result;
}

uint64_t to_seed_index(uint64_t index, uint64_t seed_length) {
    // Base case
    if (index < seed_length) {
        return index;
    }

    uint64_t total_elements_after_seed = index - (seed_length - 1);

    uint64_t prev_steps = g(total_elements_after_seed - 1);
    uint64_t total_elements_after_steps = f(prev_steps + 1);
    uint64_t offset = total_elements_after_steps - total_elements_after_seed;
    
    return to_seed_index(prev_steps + offset, seed_length);
}

int main(void) {
    char *line = NULL;
    size_t line_cap = 0;
    assert(getline(&line, &line_cap, stdin) != -1);
    char seed[64]; 
    assert(sscanf(line, "Seed: %63s\n", seed) == 1);
    uint64_t seed_len = strlen(seed);

    assert(getline(&line, &line_cap, stdin) != -1);
    uint64_t start = 0;
    assert(sscanf(line, "Password start: %ld\n", &start) == 1);
    
    assert(getline(&line, &line_cap, stdin) != -1);
    uint64_t length = 0;
    assert(sscanf(line, "Password length: %ld\n", &length) == 1);

    free(line);

    printf("Part 1: ");
    for (int i = 0; i < length; ++i) {
        uint64_t seed_index = to_seed_index(start - 1 + i, seed_len);
        fputc(seed[seed_index], stdout);
    }
    fputc('\n', stdout);


    printf("Part 2: ");
    for (int i = 0; i < length; ++i) {
        uint64_t seed_index = to_seed_index(start - 1 + i + 100000000000000, seed_len);
        fputc(seed[seed_index], stdout);
    }
    fputc('\n', stdout);

    return 0;
}
