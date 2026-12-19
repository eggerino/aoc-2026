#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_VARS 1024
#define MAX_EQS 2048

char names[MAX_VARS][7] = {0};
int names_len = 0;

float mat[MAX_EQS][MAX_VARS + 2] = {0};
int eq_len = 0;

int get_var(const char *name) {
    for (int i = 0; i < names_len; ++i) {
        if (strcmp(name, names[i]) == 0) {
            return i;
        }
    }
    assert(names_len < MAX_VARS);
    strncpy(names[names_len], name, 6);
    names[names_len][6] = '\0';
    return names_len++;
}

void parse(FILE *f) {    
    char lhs[7], rhs1[7], rhs2[7];
    double x, y;
    char *line = NULL;
    size_t line_cap = 0;
    while (getline(&line, &line_cap, f) > 0) {
        if (sscanf(line, "%6s is at %lf,%lf", lhs, &x, &y) == 3) {
            assert(eq_len < MAX_EQS);
            int var_idx = get_var(lhs);
            mat[eq_len][var_idx] = 1.0;
            mat[eq_len][MAX_VARS] = x;
            mat[eq_len][MAX_VARS + 1] = y;
            eq_len++;
        } else if (sscanf(line, "%6s is %lf,%lf from %6s", lhs, &x, &y, rhs1) == 4) {
            assert(eq_len < MAX_EQS);
            int dest_idx = get_var(lhs);
            int src_idx = get_var(rhs1);
            mat[eq_len][dest_idx] = 1.0;
            mat[eq_len][src_idx] = -1.0;
            mat[eq_len][MAX_VARS] = x;
            mat[eq_len][MAX_VARS + 1] = y;
            eq_len++;
        } else if (sscanf(line, "%6s is between %6s and %6s", lhs, rhs1, rhs2) == 3) {
            assert(eq_len < MAX_EQS);
            int mid_idx = get_var(lhs);
            int start_idx = get_var(rhs1);
            int end_idx = get_var(rhs2);
            mat[eq_len][mid_idx] = 2.0;
            mat[eq_len][start_idx] = -1.0;
            mat[eq_len][end_idx] = -1.0;
            eq_len++;
        }
    }
    free(line);
}

void solve(void) {
    // Solve via Gauß-Jordan
    int r = 0;
    for (int c = 0; c < names_len && r < eq_len; ++c) {
        int pivot = -1;
        for (int i = r; i < eq_len; ++i) {
            if (mat[i][c] != 0.0) {
                pivot = i;
                break;
            }
        }
        if (pivot == -1) {
            // All zero column -> variable in this column is eliminated
            // This column can be ignored
            continue;
        }

        if (pivot != r) {
            // Pivot is not on diagonal -> swap rows
            // Swap matrix and solution
            for (int i = c; i < names_len; ++i) {
                double temp = mat[r][i];
                mat[r][i] = mat[pivot][i];
                mat[pivot][i] = temp;
            }
            for (int i = MAX_VARS; i < MAX_VARS + 2; ++i) {
                double temp = mat[r][i];
                mat[r][i] = mat[pivot][i];
                mat[pivot][i] = temp;
            }
        }

        // Scale the row so that there is a one on the main diagonal
        double factor = 1.0 / mat[r][c];
        for (int i = c; i < names_len; ++i) {
            mat[r][i] *= factor;
        }
        mat[r][MAX_VARS] *= factor;
        mat[r][MAX_VARS + 1] *= factor;

        // Eliminate the remaining column
        for (int i = 0; i < eq_len; ++i) {
            if (i == r) continue;

            factor = mat[i][c];
            for (int k = c; k < names_len; ++k) {
                mat[i][k] = mat[i][k] - mat[r][k] * factor;
            }
            mat[i][MAX_VARS] = mat[i][MAX_VARS] - mat[r][MAX_VARS] * factor;
            mat[i][MAX_VARS + 1] = mat[i][MAX_VARS + 1] - mat[r][MAX_VARS + 1] * factor;
        }
        r++;
    }
}

void get_result(const char *var, int *x, int *y) {
    int i_var = get_var(var);
    for (int i = 0; i < eq_len; ++i) {
        if (fabs(mat[i][i_var] - 1.0) < 0.00001) {
            *x = (int)(mat[i][MAX_VARS] + 0.5);
            *y = (int)(mat[i][MAX_VARS + 1] + 0.5);
        }
    }
}

int main(int argc, char **argv) {
    parse(stdin);
    solve();

    int x, y;
    get_result("SHOVEL", &x, &y);
    printf("Part 1: %d,%d\n", x, y);
    get_result("X", &x, &y);
    printf("Part 2: %d,%d\n", x, y);
    return 0;
}
