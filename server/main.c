/*
** EPITECH PROJECT, 2026
** My Teams - Server
** File description:
** Main network loop using poll - Refactored
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>

#define MAX_CLIENTS 100

int setup_server(int port) {
    int server_fd;
    struct sockaddr_in address;
    int opt = 1;

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket failed");
        return -1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        close(server_fd);
        return -1;
    }

    return server_fd;
}

void handle_new_connection(int server_fd, struct pollfd *fds, int *nfds) {
    int new_socket;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);

    if ((new_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen)) < 0) {
        perror("Accept failed");
        return;
    }

    printf("Nouveau client connecté (fd: %d)\n", new_socket);

    if (*nfds <= MAX_CLIENTS) {
        fds[*nfds].fd = new_socket;
        fds[*nfds].events = POLLIN;
        (*nfds)++;
    } else {
        printf("Capacité maximale atteinte, connexion refusée.\n");
        close(new_socket);
    }
}

void handle_client_message(struct pollfd *fds, int index) {
    char buffer[1024] = {0};
    int valread = read(fds[index].fd, buffer, sizeof(buffer));

    if (valread == 0) {
        printf("Client déconnecté (fd: %d)\n", fds[index].fd);
        close(fds[index].fd);
        fds[index].fd = -1;
    } else if (valread > 0) {
        printf("Reçu du fd %d : %s\n", fds[index].fd, buffer);
    } else {
        perror("Read error");
    }
}

void server_loop(int server_fd) {
    struct pollfd fds[MAX_CLIENTS + 1];
    int nfds = 1;

    fds[0].fd = server_fd;
    fds[0].events = POLLIN;

    for (int i = 1; i <= MAX_CLIENTS; i++) {
        fds[i].fd = -1;
    }

    printf("Serveur en attente de connexions...\n");

    while (1) {
        if (poll(fds, nfds, -1) < 0) {
            perror("Poll error");
            break;
        }
        for (int i = 0; i < nfds; i++) {
            if (fds[i].revents & POLLIN) {
                if (fds[i].fd == server_fd) {
                    handle_new_connection(server_fd, fds, &nfds);
                } else {
                    handle_client_message(fds, i);
                }
            }
        }
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("USAGE: ./myteams_server port\n");
        return 84;
    }

    int port = atoi(argv[1]);
    int server_fd = setup_server(port);

    if (server_fd < 0) {
        return 84;
    }

    server_loop(server_fd);

    close(server_fd);
    return 0;
}