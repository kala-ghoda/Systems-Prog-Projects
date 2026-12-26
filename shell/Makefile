CC=gcc
INC=./
CFLAGS=-g -Wall -Wextra -fsanitize=address -fno-omit-frame-pointer -I$(INC)
SRCS=$(wildcard *.c)
OBJS=$(patsubst %.c, %.o, $(SRCS))
EXE=shell

all: $(EXE)

$(EXE): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJS) $(EXE)

.PHONY: all clean
