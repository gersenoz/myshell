CC = gcc
CFLAGS = -Wall -Wextra -g -O0 -Iinclude
OBJS = main.o parser.o executor.o

program: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o program

main.o: src/main.c include/shell.h
	$(CC) $(CFLAGS) -c src/main.c

clean: 
	rm -f $(OBJS) program	

parser.o: src/parser.c include/shell.h
	$(CC) $(CFLAGS) -c src/parser.c

executor.o: src/executor.c include/shell.h
	$(CC) $(CFLAGS) -c src/executor.c
