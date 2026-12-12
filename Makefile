.phony: all

all: bin/day1 bin/day2

bin/%: %.c | bin
	gcc $< -o $@

bin:
	mkdir -p bin
