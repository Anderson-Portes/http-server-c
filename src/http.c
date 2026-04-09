#include "http.h"

#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

ssize_t http_write_all(int fd, const char *buf, size_t len) {
    size_t written = 0;
    while (written < len) {
        ssize_t n = write(fd, buf + written, len - written);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (n == 0) {
            return -1;
        }
        written += (size_t)n;
    }
    return (ssize_t)written;
}

int http_send_response(int client_fd, int status_code, const char *status_text,
                       const char *content_type, const char *body) {
    char response[HTTP_BUFFER_SIZE];
    size_t body_len = strlen(body);
    int response_len = snprintf(
        response,
        sizeof(response),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        status_code, status_text, content_type, body_len, body);

    if (response_len < 0 || (size_t)response_len >= sizeof(response)) {
        return -1;
    }

    return http_write_all(client_fd, response, (size_t)response_len) < 0 ? -1 : 0;
}

int http_has_header_terminator(const char *req) {
    return strstr(req, "\r\n\r\n") != NULL;
}

int http_parse_request_line(const char *req, HttpRequest *request) {
    int matched = sscanf(req, "%15s %1023s %15s", request->method, request->path, request->version);
    return matched == 3 ? 0 : -1;
}

int http_parse_content_length(const char *req, size_t *content_length) {
    const char *header = strstr(req, "\r\nContent-Length:");
    if (header == NULL) {
        *content_length = 0;
        return 0;
    }

    header += strlen("\r\nContent-Length:");
    while (*header == ' ' || *header == '\t') {
        header++;
    }

    char *end = NULL;
    errno = 0;
    unsigned long parsed = strtoul(header, &end, 10);
    if (errno != 0 || end == header) {
        return -1;
    }
    if (*end != '\r') {
        return -1;
    }

    *content_length = (size_t)parsed;
    return 0;
}

int http_attach_body(const char *req, HttpRequest *request) {
    const char *body = strstr(req, "\r\n\r\n");
    if (body == NULL) {
        return -1;
    }
    body += 4;

    size_t content_length = 0;
    if (http_parse_content_length(req, &content_length) != 0) {
        return -1;
    }

    request->body = body;
    request->body_len = content_length;
    return 0;
}

int http_is_supported_version(const char *version) {
    return strcmp(version, "HTTP/1.1") == 0 || strcmp(version, "HTTP/1.0") == 0;
}

int http_is_safe_path(const char *path) {
    if (path[0] != '/') {
        return 0;
    }
    if (strstr(path, "..") != NULL) {
        return 0;
    }
    return 1;
}

int http_is_supported_method(const char *method) {
    return strcmp(method, "GET") == 0 || strcmp(method, "POST") == 0 ||
           strcmp(method, "PUT") == 0 || strcmp(method, "PATCH") == 0 ||
           strcmp(method, "DELETE") == 0;
}
