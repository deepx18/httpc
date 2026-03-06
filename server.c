#include "server.h"

// #define RED   "\x1b[31m"
// #define GREEN "\x1b[32m"
// #define RESET "\x1b[0m"
#define MAX_EVENTS 128
#define BUFFER_MAX 1024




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
                  char res[] = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 2\r\nConnection: close\r\n\r\nOk";
                  res[sizeof(res)] = '\0';

                  printf("%s\n", buff);
                  int b = send(fd, res, strlen(res), 0);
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
