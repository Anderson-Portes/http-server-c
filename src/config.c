#include "config.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_PORT 8080
#define DEFAULT_BACKLOG 64
#define DEFAULT_TIMEOUT_SECONDS 5

static int parse_positive_int(const char *value, int min, int max, int *out) {
    char *end = NULL;
    long parsed = strtol(value, &end, 10);
    if (end == value || *end != '\0') {
        return -1;
    }
    if (parsed < min || parsed > max) {
        return -1;
    }
    *out = (int)parsed;
    return 0;
}

static char *trim_in_place(char *s) {
    char *start = s;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }

    if (*start == '\0') {
        return start;
    }

    char *end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end)) {
        *end = '\0';
        end--;
    }

    return start;
}

static int apply_key_value(const char *key, const char *value, ServerConfig *cfg) {
    if (strcmp(key, "PORT") == 0) {
        return parse_positive_int(value, 1, 65535, &cfg->port);
    }
    if (strcmp(key, "BACKLOG") == 0) {
        return parse_positive_int(value, 1, 1024, &cfg->backlog);
    }
    if (strcmp(key, "TIMEOUT") == 0) {
        return parse_positive_int(value, 1, 300, &cfg->timeout_seconds);
    }
    return 0;
}

static int parse_dotenv_file(FILE *fp, ServerConfig *cfg) {
    char line[512];
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *trimmed = trim_in_place(line);
        if (*trimmed == '\0' || *trimmed == '#') {
            continue;
        }

        char *eq = strchr(trimmed, '=');
        if (eq == NULL) {
            return -1;
        }

        *eq = '\0';
        char *key = trim_in_place(trimmed);
        char *value = trim_in_place(eq + 1);

        if (*key == '\0' || *value == '\0') {
            return -1;
        }

        if (apply_key_value(key, value, cfg) != 0) {
            return -1;
        }
    }
    if (ferror(fp)) {
        return -1;
    }
    return 0;
}

void config_set_defaults(ServerConfig *cfg) {
    cfg->port = DEFAULT_PORT;
    cfg->backlog = DEFAULT_BACKLOG;
    cfg->timeout_seconds = DEFAULT_TIMEOUT_SECONDS;
}

int config_apply_env(ServerConfig *cfg) {
    FILE *fp = fopen(".env", "r");
    if (fp == NULL) {
        if (errno == ENOENT) {
            return 0;
        }
        return -1;
    }

    int result = parse_dotenv_file(fp, cfg);
    if (fclose(fp) != 0) {
        return -1;
    }

    return result;
}

int config_parse_args(ServerConfig *cfg, int argc, char **argv) {
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 || strcmp(argv[i], "-p") == 0) {
            if (i + 1 >= argc ||
                parse_positive_int(argv[++i], 1, 65535, &cfg->port) != 0) {
                return -1;
            }
        } else if (strcmp(argv[i], "--backlog") == 0 || strcmp(argv[i], "-b") == 0) {
            if (i + 1 >= argc ||
                parse_positive_int(argv[++i], 1, 1024, &cfg->backlog) != 0) {
                return -1;
            }
        } else if (strcmp(argv[i], "--timeout") == 0 || strcmp(argv[i], "-t") == 0) {
            if (i + 1 >= argc ||
                parse_positive_int(argv[++i], 1, 300, &cfg->timeout_seconds) != 0) {
                return -1;
            }
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            return 1;
        } else {
            return -1;
        }
    }
    return 0;
}

void config_print_usage(const char *program_name) {
    printf("Uso: %s [opcoes]\n", program_name);
    printf("Arquivo .env (na raiz, precedencia menor que CLI):\n");
    printf("  PORT, BACKLOG, TIMEOUT\n");
    printf("  -p, --port <1-65535>      Porta do servidor (padrao: %d)\n", DEFAULT_PORT);
    printf("  -b, --backlog <1-1024>    Backlog do listen (padrao: %d)\n", DEFAULT_BACKLOG);
    printf("  -t, --timeout <1-300>     Timeout I/O em segundos (padrao: %d)\n",
           DEFAULT_TIMEOUT_SECONDS);
    printf("  -h, --help                Mostra esta ajuda\n");
}
