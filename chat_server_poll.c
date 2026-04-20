#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <poll.h>
#include <time.h>

#define MAX_CLIENTS 1000

int main() {
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in addr = { .sin_family = AF_INET, .sin_addr.s_addr = INADDR_ANY, .sin_port = htons(8080) };
    bind(listener, (struct sockaddr *)&addr, sizeof(addr));
    listen(listener, 5);

    struct pollfd fds[MAX_CLIENTS];
    char *client_names[MAX_CLIENTS] = {NULL}; // Lưu ID của client
    int nfds = 1;

    fds[0].fd = listener;
    fds[0].events = POLLIN;

    printf("Chat Server (Poll) đang chạy trên cổng 8080...\n");

    while (1) {
        if (poll(fds, nfds, -1) < 0) break;

        if (fds[0].revents & POLLIN) {
            int client = accept(listener, NULL, NULL);
            if (nfds < MAX_CLIENTS) {
                fds[nfds].fd = client;
                fds[nfds].events = POLLIN;
                client_names[nfds] = NULL; // Chưa đăng nhập
                nfds++;
                send(client, "Hay nhap ID theo cu phap: client_id: client_name\n", 49, 0);
            } else close(client);
        }

        for (int i = 1; i < nfds; i++) {
            if (fds[i].revents & POLLIN) {
                char buf[512];
                int len = recv(fds[i].fd, buf, sizeof(buf) - 1, 0);
                if (len <= 0) {
                    close(fds[i].fd);
                    free(client_names[i]);
                    fds[i] = fds[nfds - 1]; // Đưa phần tử cuối vào chỗ trống
                    client_names[i] = client_names[nfds - 1];
                    nfds--; i--; continue;
                }
                buf[len] = 0;

                if (client_names[i] == NULL) { // Xử lý đăng nhập
                    char cmd[32], name[32];
                    if (sscanf(buf, "%s %s", cmd, name) == 2 && strcmp(cmd, "client_id:") == 0) {
                        client_names[i] = strdup(name);
                        send(fds[i].fd, "Dang nhap thanh cong!\n", 22, 0);
                    } else send(fds[i].fd, "Sai cu phap! Yeu cau: client_id: name\n", 38, 0);
                } else { // Chuyển tiếp tin nhắn kèm thời gian
                    time_t rawtime; time(&rawtime);
                    struct tm *info = localtime(&rawtime);
                    char timestamp[32], forward_msg[1024];
                    strftime(timestamp, sizeof(timestamp), "%Y/%m/%d %I:%M:%S%p", info);
                    
                    sprintf(forward_msg, "%s %s: %s", timestamp, client_names[i], buf);
                    for (int j = 1; j < nfds; j++) {
                        if (j != i && client_names[j] != NULL) send(fds[j].fd, forward_msg, strlen(forward_msg), 0);
                    }
                }
            }
        }
    }
    return 0;
}