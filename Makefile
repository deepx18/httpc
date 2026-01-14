CC = gcc
FLAGS = -o 

server: server.c 
	$(CC) $(FLAGS) $@ $^

clean:
	rm server
