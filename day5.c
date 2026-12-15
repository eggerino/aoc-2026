#include <assert.h>
#include <regex.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    enum {
        DIGIT,
        MULTIPLY,
        DIVIDE,
        SUBSTITUTE,
        OCTET,
        BACKSPACE,
    } kind;
    union {
        int number;
        struct {
            char source;
            char target;
        };
    };
} button_t;

#define BUTTONS_CAP 32
button_t buttons[BUTTONS_CAP] = {0};
int buttons_len = 0;

#define DISPLAY_CAP 16
char display[DISPLAY_CAP] = {0};

#define RESULT_MAP_CAP 10000
unsigned char result_map[RESULT_MAP_CAP] = {0};

void parse_buttons_regex(const char *line, const char *pattern, void (*inserter)(const char *)) {
    regex_t regex;
    int error = regcomp(&regex, pattern, REG_EXTENDED);
    assert(!error);

    regmatch_t match;
    const char *cursor = line;
    while (regexec(&regex, cursor, 1, &match, 0) == 0) {
        assert(buttons_len < BUTTONS_CAP);
        inserter(cursor + match.rm_so);
        buttons_len++;
        cursor += match.rm_eo;
    }

    regfree(&regex);
}

void insert_digit_button(const char *buffer) {
    buttons[buttons_len].kind = DIGIT;
    buttons[buttons_len].number = atoi(buffer + 1);
}

void insert_multiply_button(const char *buffer) {
    buttons[buttons_len].kind = MULTIPLY;
    buttons[buttons_len].number = atoi(buffer + 2);
}

void insert_divide_button(const char *buffer) {
    buttons[buttons_len].kind = DIVIDE;
    buttons[buttons_len].number = atoi(buffer + 2);
}

void insert_substitute_button(const char *buffer) {
    buttons[buttons_len].kind = SUBSTITUTE;
    buttons[buttons_len].source = buffer[1];
    buttons[buttons_len].target = buffer[4];
}

void insert_octet_button(const char *buffer) {
    buttons[buttons_len].kind = OCTET;
}

void insert_backspace_button(const char *buffer) {
    buttons[buttons_len].kind = BACKSPACE;
}

void parse_buttons(const char *line) {
    parse_buttons_regex(line, "\\[[0-9]\\]", insert_digit_button);
    parse_buttons_regex(line, "\\[[*][0-9]\\]", insert_multiply_button);
    parse_buttons_regex(line, "\\[/[0-9]\\]", insert_divide_button);
    parse_buttons_regex(line, "\\[[0-9]->[0-9]\\]", insert_substitute_button);
    parse_buttons_regex(line, "\\[oct\\]", insert_octet_button);
    parse_buttons_regex(line, "\\[bksp\\]", insert_backspace_button);
}

int press_subsitute_button(char source, char target, int current) {
    int n = snprintf(display, DISPLAY_CAP, "%d", current);
    assert(n < DISPLAY_CAP);
    for (int i = 0; i < n; ++i) {
        if (display[i] == source) {
            display[i] = target;
        }
    }
    return atoi(display);
}

int press_octet_button(int current) {
    int n = snprintf(display, DISPLAY_CAP, "%o", current);
    assert(n < DISPLAY_CAP);
    return atoi(display);
}

void solve(int depth, int current, int part2) {
    if (!part2 && depth == 4) return;

    int next = 0;
    for (int i = 0; i < buttons_len; ++i) {
        switch (buttons[i].kind) {
            case DIGIT:
                next = current * 10 + buttons[i].number;
                break;

            case MULTIPLY:
                next = current * buttons[i].number;
                break;

            case DIVIDE:
                next = current / buttons[i].number;
                break;
            
            case SUBSTITUTE:
                next = press_subsitute_button(buttons[i].source, buttons[i].target, current);
                break;

            case OCTET:
                next = press_octet_button(current);
                break;

            case BACKSPACE:
                next = current / 10;
                break;
            
            default:
                assert("Unreachable. Non exhaustive pattern matching");
        }

        // Cap the number at 4 digits
        next = next < 10000 ? next : current;
        assert(next < RESULT_MAP_CAP);

        // Already seen the value
        if (result_map[next] && part2) {
            continue;
        }
        result_map[next] = depth;

        solve(depth + 1, next, part2);
    }
}

int sum_of_results(void) {
    int sum = 0;
    for (int i = 0; i < RESULT_MAP_CAP; ++i) {
        if (result_map[i]) {
            sum += i;
        }
    }
    return sum;
}

int main(void) {
    char *line = NULL;
    size_t line_cap = 0;
    assert(getline(&line, &line_cap, stdin) != -1);
    parse_buttons(line);
    free(line);

    solve(1, 0, 0);
    printf("Part 1: %d\n", sum_of_results());

    memset(result_map, 0, RESULT_MAP_CAP);
    solve(1, 0, 1);
    printf("Part 2: %d\n", sum_of_results());

    return 0;
}
