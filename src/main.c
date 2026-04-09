#include "config.h"
#include "server.h"

int main(int argc, char **argv) {
    ServerConfig cfg;
    config_set_defaults(&cfg);
    if (config_apply_env(&cfg) != 0) {
        config_print_usage(argv[0]);
        return 1;
    }

    int parse_result = config_parse_args(&cfg, argc, argv);
    if (parse_result == 1) {
        config_print_usage(argv[0]);
        return 0;
    }
    if (parse_result != 0) {
        config_print_usage(argv[0]);
        return 1;
    }

    return server_run(&cfg);
}