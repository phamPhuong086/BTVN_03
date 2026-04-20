#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <poll.h>

int main(int argc, char *argv[]) {
    // 1. Thiết lập cổng mặc định là 8080
    int port = 8080; 

    // 2. Nếu người dùng nhập tham số (ví dụ: ./client 8888) thì lấy tham số đó
    if (argc > 1) {
        port = atoi(argv[1]);
    }

    int client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (client == -1) {
        perror("socket() failed");
        return 1;
    }

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(port); // Sử dụng biến port đã xử lý
    
    if (connect(client, (struct sockaddr *)&addr, sizeof(addr))) {
        perror("connect() failed");
        close(client);
        return 1;
    }

    printf("Đã kết nối thành công đến cổng: %d\n", port);
    
    struct pollfd fds[2];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    fds[1].fd = client;
    fds[1].events = POLLIN;

    char buf[1024];

    while (1) {
        // poll() với timeout -1 (đợi vô thời hạn)
        int ret = poll(fds, 2, -1);
        if (ret < 0) {
            perror("poll() failed");
            break;
        }

        // Xử lý dữ liệu từ bàn phím
        if (fds[0].revents & POLLIN) {
            if (fgets(buf, sizeof(buf), stdin) != NULL) {
                // Xóa ký tự xuống dòng để gửi chuỗi "sạch" lên server
                buf[strcspn(buf, "\r\n")] = 0;
                if (strlen(buf) > 0) {
                    send(client, buf, strlen(buf), 0);
                }
            }
        }

        // Xử lý dữ liệu từ server trả về
        if (fds[1].revents & POLLIN) {
            int len = recv(client, buf, sizeof(buf) - 1, 0);
            if (len <= 0) {
                printf("Kết nối bị ngắt từ Server.\n");
                break;
            }
            buf[len] = 0;
            printf("%s\n", buf);
            fflush(stdout);
        }
    }

    close(client);
    return 0;
}