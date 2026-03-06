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


// #define RED   "\x1b[31m"
// #define GREEN "\x1b[32m"
// #define RESET "\x1b[0m"
#define PORT 8000
#define MAX_EVENTS 128
#define BUFFER_MAX 1024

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


int main(int argc, char *argv[]) {
  int socketFD = create_socket();
  struct sockaddr_in address = create_sockaddr_struct();
  clear_port(socketFD);
  int bind_result = bind_socket_to_addr(socketFD, address);
  listen_setup(socketFD);

  printf("Server listening on port: %d\n", PORT);

  fcntl(socketFD, F_SETFL, O_NONBLOCK);

  int epfd = epoll_create1(0);

  struct epoll_event main_ev;
  main_ev.events = EPOLLIN;
  main_ev.data.fd = socketFD;

  epoll_ctl(epfd, EPOLL_CTL_ADD, socketFD, &main_ev);

  struct epoll_event events[MAX_EVENTS];

  for (;;) {
      int n = epoll_wait(epfd, (struct epoll_event *)&events, MAX_EVENTS, -1);

      for (int i = 0; i < n; i++) {
          int fd = events[i].data.fd;

          if (fd == socketFD) {

              for (;;) {
                  int client_fd = accept(socketFD, NULL, NULL);
                  if (client_fd < 0)
                      break;

                  fcntl(client_fd, F_SETFL, O_NONBLOCK);

                  main_ev.events = EPOLLIN;
                  main_ev.data.fd = client_fd;
                  epoll_ctl(epfd, EPOLL_CTL_ADD, client_fd, &main_ev);
              }

          } else {
              char buff[BUFFER_MAX];
              int bytes = read(fd, &buff, BUFFER_MAX);

              if (bytes <= 0) {
                  close(fd);
                  epoll_ctl(epfd, EPOLL_CTL_DEL, fd, &main_ev);
              } else {
                  char res[] = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 2\r\n\r\nOk";
                  res[sizeof(res)] = '\0';

                  printf("%s\n", buff);
                  int b = send(fd, res, sizeof(res), 0);
                  printf("%d\n", b);
              }

              bzero(&buff, BUFFER_MAX);
          }

      }
  }


    // int clientSocketFd = accept_cnx(socketFD);
    // send_response_data(clientSocketFd, false);
    // if (socketFD != -1) printf("hadxi machi à marche\n");

    // if (clientSocketFd != -1 && socketFD != -1) {
    //     clientSocketFd = accept_cnx(socketFD);
    //     send_response_data(clientSocketFd, true);
    //     printf("hadxi à marche\n");
    // }

    // clean_fds(2, socketFD, clientSocketFd);
    close(socketFD);
    close(epfd);
  return 0;
}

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
    char *path = malloc(sizeof(char) * 64);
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
