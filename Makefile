.phony: all

all: bin/day1

bin:
	mkdir -p bin

bin/day1: day1.c | bin
	gcc day1.c -o bin/day1
