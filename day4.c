#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROGRAM_CAP 32 * 1024
char program[PROGRAM_CAP] = {0};

#define TOTAL_INPUT_CAP 32 * 1024
char total_input[TOTAL_INPUT_CAP] = {0};

bool is_min_program_len(const char *pattern, size_t pattern_len, size_t program_len) {
    // Initialize the program with the pattern (start).
    assert(program_len <= PROGRAM_CAP);
    memcpy(program, pattern, program_len);

    // Check if the program can produce the pattern
    for (size_t i = 0; i < pattern_len; ++i) {
        // A wildcard in the pattern is always valid.
        if (pattern[i] == '?') {
            continue;
        }

        char *instruction_ptr = &program[i % program_len];
        
        // If the current instruction is a wildcard,
        // make it the concrete character of the pattern.
        if (*instruction_ptr == '?') {
            *instruction_ptr = pattern[i];
            continue;
        }

        // If the instruction produces the required pattern,
        // it is still valid.
        if (*instruction_ptr == pattern[i]) {
            continue;
        }

        // The instruction produces an invalid pattern.
        return false;
    }

    // The whole pattern is produced successfully.
    return true;
}

size_t get_min_program_len(const char *pattern, size_t pattern_len) {
    // Brute force all possibilities
    for (size_t i = 1; i <= pattern_len; ++i) {
        if (is_min_program_len(pattern, pattern_len, i)) {
            return i;
        }
    }

    assert("Unreachable. The minimum program length must be at most the length of the pattern");
    return 0;;
}

int main(void) {
    char *line = NULL;
    size_t line_cap = 0;
    ssize_t chars_read = 0;
    ssize_t total_input_len = 0;
    size_t sum_by_line = 0;
    while ((chars_read = getline(&line, &line_cap, stdin)) != -1) {
        ssize_t line_len = chars_read - 1;  // Exclude the new line
        
        // Concatinate the input lines
        total_input_len += line_len;
        assert(total_input_len <= TOTAL_INPUT_CAP);
        strncat(total_input, line, line_len);

        sum_by_line += get_min_program_len(line, line_len);
    }
    free(line);
    printf("Part 1: %zu\n", sum_by_line);
    printf("Part 2: %zu\n", get_min_program_len(total_input, total_input_len));

    return 0;
}
