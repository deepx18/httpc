#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdarg.h>
#include <bits/types/struct_iovec.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/epoll.h>
#include <time.h>
#include <unistd.h>


#define PORT 8000


int create_socket(void);
struct sockaddr_in create_sockaddr_struct(void);
void clear_port(int);
int bind_socket_to_addr(int, struct sockaddr_in);
void listen_setup(int);
int accept_cnx(int);
char* recv_data(int);
char* get_request_file_path(char*);
void send_response_data(int, bool);
void clean_fds(int, ...);




int create_socket(void) {
    int sfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sfd == 0) {
      fprintf(stderr, "ERROR: Failled creating the socket!");
      exit(1);
    }
    return sfd;
}

struct sockaddr_in create_sockaddr_struct() {
    return (struct sockaddr_in) {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = INADDR_ANY
    };
}

void clear_port(int sfd) {
  // NOTE: making sure that i can re-use the port even though it's closed just
  // NOTE: now ...
  int opt = 1;
  setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  return;
}

int bind_socket_to_addr(int sfd, struct sockaddr_in address) {

    int result = bind(sfd, (struct sockaddr *)&address, sizeof(address));
    if (result == -1) {
        fprintf(stderr, "ERROR: Failled binding the socket!");
        exit(1);
    }

    return result;
}

void listen_setup(int sfd) {
    int result = listen(sfd, 5);
    if (result == -1) {
        fprintf(stderr, "ERORR: Failed to listen to incoming connections ...");
        exit(1);
    }

    return;
}

int accept_cnx(int sfd) {
    int cfd = accept(sfd, NULL, NULL);
    if (cfd == -1) {
        fprintf(stderr, "ERROR: Failed accepting the connection ...");
        exit(1);
    }

    return cfd;
}

char* recv_data(int cfd) {
    char buffer[1024];
    memset(buffer, '\0', 1024);
    size_t bytes = recv(cfd, buffer, sizeof(buffer) - 1, 0);
    char *bf = buffer;

    return bf;
}

char* get_request_file_path(char *buffer) {
    // printf("1\n");
    char *path = (char*)malloc(sizeof(char) * 64);
    // printf("1\n");
    char *f = buffer + 5;
    // printf("1\n");
    int place;

    if (buffer[5] == ' ') {
        path = "index.html";
    } else {
        place = strchr(f, ' ') - buffer;
        strncpy(path, buffer + 5, place - 5);
    }
    // printf("1\n");

    return path;
}

void send_response_data(int cfd, bool isCSS) {
    char buffer[1024];
    memset(buffer, '\0', 1024);
    recv(cfd, buffer, sizeof(buffer) - 1, 0);

    char *path = malloc(sizeof(char) * 64);
    char *f = buffer + 5;
    int place;

    if (buffer[5] == ' ') {
        path = "index.html";
    } else {
        place = strchr(f, ' ') - buffer;
        strncpy(path, buffer + 5, place - 5);
    }

    FILE *fp = fopen(path, "r");
    char http_data[1024];
    int fileLength = fread(http_data, sizeof(char), sizeof(http_data), fp);
    fclose(fp);
    printf("222\n");

    http_data[fileLength] = '\0';

    char http_response[2048] = "HTTP/1.1 200 OK\r\n";
    if (isCSS) strcat(http_response, "Content-Type: text/css\r\n\n\r");
    else strcat(http_response, "\n\r");

    strcat(http_response, http_data);
    int bytes = send(cfd, http_response, sizeof(http_response), 0);
    if (bytes == -1) {
        fprintf(stderr, "ERROR: Failed sending data back to client ...\n");
        exit(1);
    }


    return;
}

void clean_fds(int count, ...) {
    va_list args;
    va_start(args, count);

    for (int i = 0; i < count; i++) {
        close(va_arg(args, int));
    }
    va_end(args);
}
