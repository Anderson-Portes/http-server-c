#include "router.h"

#include "http.h"

#include <string.h>

int router_handle(int client_fd, const HttpRequest *req) {
    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/") == 0) {
        return http_send_response(client_fd, 200, "OK", "text/html; charset=UTF-8",
                                  "<h1>Servidor HTTP em C</h1>\n");
    }

    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/health") == 0) {
        return http_send_response(client_fd, 200, "OK", "application/json; charset=UTF-8",
                                  "{\"status\":\"ok\"}\n");
    }

    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/resource") == 0) {
        return http_send_response(client_fd, 201, "Created", "application/json; charset=UTF-8",
                                  "{\"message\":\"resource created\"}\n");
    }

    if (strcmp(req->method, "PUT") == 0 && strcmp(req->path, "/resource") == 0) {
        return http_send_response(client_fd, 200, "OK", "application/json; charset=UTF-8",
                                  "{\"message\":\"resource replaced\"}\n");
    }

    if (strcmp(req->method, "PATCH") == 0 && strcmp(req->path, "/resource") == 0) {
        return http_send_response(client_fd, 200, "OK", "application/json; charset=UTF-8",
                                  "{\"message\":\"resource updated\"}\n");
    }

    if (strcmp(req->method, "DELETE") == 0 && strcmp(req->path, "/resource") == 0) {
        return http_send_response(client_fd, 204, "No Content", "text/plain; charset=UTF-8", "");
    }

    return http_send_response(client_fd, 404, "Not Found", "text/plain; charset=UTF-8", "404 Not Found\n");
}

int router_status_for_request(const HttpRequest *req) {
    if (strcmp(req->method, "GET") == 0 &&
        (strcmp(req->path, "/") == 0 || strcmp(req->path, "/health") == 0)) {
        return 200;
    }
    if (strcmp(req->path, "/resource") == 0) {
        if (strcmp(req->method, "POST") == 0) {
            return 201;
        }
        if (strcmp(req->method, "PUT") == 0 || strcmp(req->method, "PATCH") == 0) {
            return 200;
        }
        if (strcmp(req->method, "DELETE") == 0) {
            return 204;
        }
    }
    return 404;
}
