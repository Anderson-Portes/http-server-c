#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    int port;
    int backlog;
    int timeout_seconds;
} ServerConfig;

void config_set_defaults(ServerConfig *cfg);
int config_apply_env(ServerConfig *cfg);
int config_parse_args(ServerConfig *cfg, int argc, char **argv);
void config_print_usage(const char *program_name);

#endif
