// simple HTTP server - by Patrik Nagy, 11.12.2026

#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8089

int main(void)
{
    char Browser_Request[64] = {0};
    char Browser_Request_path[1024] = {0};
    int server_fd, client_fd;
    ssize_t valread;
    struct sockaddr_in addr;
    socklen_t addrlen = sizeof(addr);
    char buffer[1024];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
    {
        perror("socket failed");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        perror("setsockopt(SO_REUSEADDR) failed");
        close(server_fd);
        return 1;
    }

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("bind failed");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 10) < 0)
    {
        perror("listen failed");
        close(server_fd);
        return 1;
    }

    printf("Listening on port %d...\n", PORT);
    FILE *fptr;

    while (1)
    {
        client_fd = accept(server_fd, (struct sockaddr *)&addr, &addrlen);
        if (client_fd < 0)
        {
            perror("accept failed");
            continue;
        }

        while ((valread = read(client_fd, buffer, sizeof(buffer) - 1)) > 0)
        {
            buffer[valread] = '\0';
            printf("%s", buffer);

            int i = 0;
            int req_idx = 0;
            int path_idx = 0;
            int space_count = 0;

            while (buffer[i] != '\0' && buffer[i] != '\r' && buffer[i] != '\n')
            {
                if (buffer[i] == ' ')
                {
                    space_count++;
                    if (space_count >= 2)
                    {
                        break; // stop before "HTTP/1.1"
                    }
                }
                else if (space_count == 0)
                {
                    if (req_idx < (int)sizeof(Browser_Request) - 1)
                    {
                        Browser_Request[req_idx++] = buffer[i];
                    }
                }
                else if (space_count == 1)
                {
                    if (path_idx < (int)sizeof(Browser_Request_path) - 1)
                    {
                        Browser_Request_path[path_idx++] = buffer[i];
                    }
                }
                i++;
            }

            Browser_Request[req_idx] = '\0';
            Browser_Request_path[path_idx] = '\0';

            printf("Method: %s | Path: %s\n\n\n", Browser_Request, Browser_Request_path);

            char file_path[1024];

            if (strcmp(Browser_Request_path, "/") == 0)
            {
                snprintf(file_path, sizeof(file_path), "./index.html");
            }
            else
            {
                snprintf(file_path, sizeof(file_path), ".%s", Browser_Request_path);
            }
            const char *ext = strrchr(file_path, '.');
            const char *contentType = "application/octet-stream";

            if (ext != NULL)
            {
                if (strcmp(ext, ".html") == 0 || strcmp(ext, ".htm") == 0)
                    contentType = "text/html";
                else if (strcmp(ext, ".css") == 0)
                    contentType = "text/css";
                else if (strcmp(ext, ".js") == 0)
                    contentType = "application/javascript";
                else if (strcmp(ext, ".json") == 0)
                    contentType = "application/json";
                else if (strcmp(ext, ".png") == 0)
                    contentType = "image/png";
                else if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0)
                    contentType = "image/jpeg";
            }

            FILE *fptr = fopen(file_path, "rb");
            if (fptr == NULL)
            {
                const char *not_found = "HTTP/1.1 404 Not Found\r\nContent-Length: 9\r\nConnection: close\r\n\r\nNot Found";
                send(client_fd, not_found, strlen(not_found), 0);
                break;
            }

            // read file into body buffer
            char body[2097152]; // ... co uz.
            size_t body_len = 0;

            while (body_len < sizeof(body) - 1)
            {
                size_t n = fread(body + body_len, 1, sizeof(body) - 1 - body_len, fptr);
                if (n == 0)
                    break;
                body_len += n;
            }
            body[body_len] = '\0';
            fclose(fptr);

            // Build the header
            char header[512];
            int header_len = snprintf(header, sizeof(header), "HTTP/1.1 200 OK\r\nContent-Length: %zu\r\nContent-Type: %s\r\nConnection: close\r\n\r\n", body_len, contentType);

            send(client_fd, header, (size_t)header_len, 0);
            send(client_fd, body, body_len, 0);
            fflush(stdout);
        }

        if (valread < 0)
        {
            perror("read failed");
        }

        close(client_fd);
    }

    close(server_fd);
    return 0;
}