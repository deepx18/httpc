CC = gcc
FLAGS = -Wall -ggdb -std=c11 -Wextra -pedantic -o 

server: server.c 
	$(CC) $(FLAGS) $@ $^

clean:
	rm server
