CC     = gcc
CFLAGS = -Wall -Wextra -g -pthread

all: correct deadlock race

correct:
	$(CC) $(CFLAGS) -o 1_correct  1_linux_correct.c

deadlock:
	$(CC) $(CFLAGS) -o 2_deadlock 2_linux_deadlock.c

race:
	$(CC) $(CFLAGS) -o 3_race     3_linux_race.c

clean:
	rm -f 1_correct 2_deadlock 3_race
