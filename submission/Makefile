CC = gcc
CFLAGS = -Wall -Wextra -ggdb -fno-omit-frame-pointer
TARGET = main

SRCS = main.c \
	   symtable.c \
	   scope_table.c \
	   ast.c \
	   codegen.c \
	   expression.c \
	   ir.c \
	   parser.c \
	   scanner.c \
	   sem_analyzer.c \
	   tac.c

OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean

