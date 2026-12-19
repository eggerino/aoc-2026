.phony: all

all: bin/day1 bin/day2 bin/day3 bin/day4 bin/day5 bin/day6 bin/day7 bin/day8 bin/day9 bin/day10 bin/day11 bin/day12

bin/%: %.c | bin
	cc -O3 $< -o $@ -lm

bin:
	mkdir -p bin
