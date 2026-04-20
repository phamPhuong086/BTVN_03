#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <poll.h>

#define MAX_CLIENTS 1000

int main() {
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in addr = { .sin_family = AF_INET, .sin_addr.s_addr = INADDR_ANY, .sin_port = htons(8080) };
    bind(listener, (struct sockaddr *)&addr, sizeof(addr));
    listen(listener, 5);

    struct pollfd fds[MAX_CLIENTS];
    int logged_in[MAX_CLIENTS] = {0};
    int nfds = 1;

    fds[0].fd = listener;
    fds[0].events = POLLIN;

    printf("Telnet Server (Poll) đang chạy trên cổng 8080...\n");

    while (1) {
        if (poll(fds, nfds, -1) < 0) break;

        if (fds[0].revents & POLLIN) {
            int client = accept(listener, NULL, NULL);
            if (nfds < MAX_CLIENTS) {
                fds[nfds].fd = client;
                fds[nfds].events = POLLIN;
                logged_in[nfds] = 0;
                nfds++;
                send(client, "Username Password: ", 19, 0);
            } else close(client);
        }

        for (int i = 1; i < nfds; i++) {
            if (fds[i].revents & POLLIN) {
                char buf[512], user[64], pass[64], line[128];
                int len = recv(fds[i].fd, buf, sizeof(buf) - 1, 0);
                if (len <= 0) {
                    close(fds[i].fd);
                    fds[i] = fds[nfds - 1];
                    logged_in[i] = logged_in[nfds - 1];
                    nfds--; i--; continue;
                }
                buf[len] = 0; if (buf[len-1] == '\n' || buf[len-1] == '\r') buf[len-1] = 0;

                if (!logged_in[i]) {
                    int found = 0;
                    FILE *f = fopen("users.txt", "r");
                    while (f && fgets(line, sizeof(line), f)) {
                        char u[64], p[64]; sscanf(line, "%s %s", u, p);
                        if (sscanf(buf, "%s %s", user, pass) == 2 && strcmp(user, u) == 0 && strcmp(pass, p) == 0) {
                            found = 1; break;
                        }
                    }
                    if (f) fclose(f);
                    if (found) {
                        logged_in[i] = 1;
                        send(fds[i].fd, "Login OK. Nhap lenh: ", 21, 0);
                    } else send(fds[i].fd, "Sai account. Nhap lai: ", 23, 0);
                } else {
                    char cmd[1024];
                    sprintf(cmd, "%s > out.txt", buf);
                    system(cmd);
                    FILE *f = fopen("out.txt", "r");
                    while (f && (len = fread(buf, 1, sizeof(buf), f)) > 0) send(fds[i].fd, buf, len, 0);
                    if (f) fclose(f);
                }
            }
        }
    }
    return 0;
}