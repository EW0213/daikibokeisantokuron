CC = gcc
OPT ?= -O3
CFLAGS = $(OPT) -std=c11 -Wall -Wextra -fopenmp
LDLIBS = -fopenmp -lm
.PHONY: all clean
all: matmul
matmul: main.c matmul.c matmul.h
	$(CC) $(CFLAGS) main.c matmul.c -o $@ $(LDLIBS)
clean:
	rm -f matmul
