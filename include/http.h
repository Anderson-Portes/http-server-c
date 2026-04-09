#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>
#include <sys/types.h>

#define HTTP_BUFFER_SIZE 8192
#define HTTP_METHOD_SIZE 16
#define HTTP_PATH_SIZE 1024
#define HTTP_VERSION_SIZE 16

typedef struct {
    char method[HTTP_METHOD_SIZE];
    char path[HTTP_PATH_SIZE];
    char version[HTTP_VERSION_SIZE];
    const char *body;
    size_t body_len;
} HttpRequest;

ssize_t http_write_all(int fd, const char *buf, size_t len);
int http_send_response(int client_fd, int status_code, const char *status_text,
                       const char *content_type, const char *body);
int http_has_header_terminator(const char *req);
int http_parse_request_line(const char *req, HttpRequest *request);
int http_parse_content_length(const char *req, size_t *content_length);
int http_attach_body(const char *req, HttpRequest *request);
int http_is_supported_version(const char *version);
int http_is_safe_path(const char *path);
int http_is_supported_method(const char *method);

#endif
