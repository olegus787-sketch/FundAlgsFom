CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g -O1
LDLIBS = -lm
LABS = lab1 lab2 lab3 lab4 lab5 lab6 lab7 lab8 lab9 lab10

all: $(LABS)

$(LABS): %: %.c
	$(CC) $(CFLAGS) $< $(LDLIBS) -o $@

lab4 lab7 lab8 lab10: file_input.h

clean:
	rm -f $(LABS)

.PHONY: all clean

check: all
	sh tests.sh

memcheck: all
	CHECK_MEMORY=1 sh tests.sh

.PHONY: check memcheck
