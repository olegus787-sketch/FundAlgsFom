CC ?= cc
CFLAGS ?= -std=c11 -O2 -g -Wall -Wextra -Wpedantic
LDLIBS = -lm
LABS = lab1 lab2 lab3 lab4 lab5 lab6 lab7 lab8 lab9 lab10

all: $(LABS)
$(LABS): %: %.c status.h
	$(CC) $(CFLAGS) $< $(LDFLAGS) $(LDLIBS) -o $@
lab2 lab4: records.h
lab5 lab6: conversions.h
format_test: format_test.c lab5.c lab6.c status.h conversions.h
	$(CC) $(CFLAGS) -DNO_DEMO format_test.c lab5.c lab6.c $(LDFLAGS) $(LDLIBS) -o $@
check: all format_test
	sh tests.sh
memcheck: all format_test
	CHECK_MEMORY=1 sh tests.sh
clean:
	rm -f $(LABS) format_test
.PHONY: all check memcheck clean
