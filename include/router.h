#ifndef ROUTER_H
#define ROUTER_H

#include "http.h"

int router_handle(int client_fd, const HttpRequest *req);
int router_status_for_request(const HttpRequest *req);

#endif
