#include "server.h"

#include "http.h"
#include "router.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

int server_run(const ServerConfig *cfg) {
    int server_fd;
    struct sockaddr_in server_addr;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt(SO_REUSEADDR)");
        close(server_fd);
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons((uint16_t)cfg->port);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, cfg->backlog) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("Servidor HTTP robusto em http://localhost:%d\n", cfg->port);

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("accept");
            continue;
        }

        struct timeval timeout = {cfg->timeout_seconds, 0};
        if (setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0 ||
            setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) < 0) {
            perror("setsockopt(timeout)");
            close(client_fd);
            continue;
        }

        char buffer[HTTP_BUFFER_SIZE];
        ssize_t n = read(client_fd, buffer, sizeof(buffer) - 1);
        if (n <= 0) {
            close(client_fd);
            continue;
        }
        buffer[n] = '\0';

        char client_ip[INET_ADDRSTRLEN] = {0};
        if (inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip)) == NULL) {
            strncpy(client_ip, "-", sizeof(client_ip) - 1);
        }

        HttpRequest req = {0};
        int status_code = 500;

        if (!http_has_header_terminator(buffer) || http_parse_request_line(buffer, &req) < 0) {
            status_code = 400;
            (void)http_send_response(client_fd, 400, "Bad Request", "text/plain; charset=UTF-8",
                                     "400 Bad Request\n");
        } else if (!http_is_supported_version(req.version)) {
            status_code = 400;
            (void)http_send_response(client_fd, 400, "Bad Request", "text/plain; charset=UTF-8",
                                     "Unsupported HTTP version\n");
        } else if (!http_is_supported_method(req.method)) {
            status_code = 405;
            (void)http_send_response(client_fd, 405, "Method Not Allowed",
                                     "text/plain; charset=UTF-8",
                                     "405 Method Not Allowed\n");
        } else if (!http_is_safe_path(req.path)) {
            status_code = 400;
            (void)http_send_response(client_fd, 400, "Bad Request", "text/plain; charset=UTF-8",
                                     "Invalid path\n");
        } else if (http_attach_body(buffer, &req) != 0) {
            status_code = 400;
            (void)http_send_response(client_fd, 400, "Bad Request", "text/plain; charset=UTF-8",
                                     "Invalid Content-Length\n");
        } else {
            size_t available_body = (size_t)(buffer + n - req.body);
            if (req.body_len > available_body) {
                status_code = 400;
                (void)http_send_response(client_fd, 400, "Bad Request",
                                         "text/plain; charset=UTF-8",
                                         "Request body incomplete\n");
            } else {
                status_code = router_status_for_request(&req);
                (void)router_handle(client_fd, &req);
            }
        }

        printf("%s \"%s %s %s\" %d\n", client_ip, req.method[0] ? req.method : "-",
               req.path[0] ? req.path : "-", req.version[0] ? req.version : "-", status_code);

        close(client_fd);
    }

    close(server_fd);
    return 0;
}
