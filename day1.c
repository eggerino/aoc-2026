#include <assert.h>
#include <stdlib.h>
#include <stdio.h>

// Assume the largest id is below 1024
#define COUNTERS_SIZE 1024
int counters[COUNTERS_SIZE] = {0};

void count_ids(FILE *f) {
	char *line = NULL;
	size_t line_size = 0;
	while (getline(&line, &line_size, f) != -1) {
		// Skip empty lines
		if (line_size == 0) {
			continue;
		}

		int id = atoi(line);
		assert(id < COUNTERS_SIZE);
		counters[id]++;

	}
	free(line);
}

void find_by(int(*pred)(int, int), int n, int *result) {
	for (int i = 0; i < COUNTERS_SIZE; ++i) {
		if (counters[i] == 0) {
			continue;
		}

		for (int i_slot = 0; i_slot < n; ++i_slot) {
			if (pred(i, result[i_slot])) {
				int id = i;
				int temp;
				for (; i_slot < n; ++i_slot) {
					temp = result[i_slot];
					result[i_slot] = id;
					id = temp;
				}
			}
		}
	}
}

int most_pred(int id, int cur_id) {
	return counters[id] > counters[cur_id];
}

int least_pred(int id, int cur_id) {
	return cur_id == 0 || counters[id] < counters[cur_id];
}

int main(void) {
	count_ids(stdin);

	int most_common[3] = {0};
	int least_common[3] = {0};
	find_by(most_pred, 3, most_common);
	find_by(least_pred, 3, least_common);

	printf("Part 1: %d\n", most_common[0] * most_common[1] * most_common[2]);
	printf("Part 2: %d\n", least_common[0] * least_common[1] * least_common[2]);

	return 0;
}

