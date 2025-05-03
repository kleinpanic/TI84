#include "config.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void print_help(void) {
    printf(
        "Usage: ti84emu [options]\n"
        "Options:\n"
        "  --help             Show this help message\n"
        "  --version          Show emulator version\n"
        "  --ui <model>       UI model: ti84, ti84p, ti84pse\n"
        "  --sound            Enable click sounds\n"
        "  --no-sound         Disable click sounds\n"
        "  --battery          Enable battery simulation (default)\n"
        "  --no-battery       Disable battery simulation\n"
    );
    exit(0);
}

void parse_args(int argc, char *argv[], config_t *cfg) {
    // Defaults
    cfg->ui_model     = UI_TI84;
    cfg->enable_sound = false;
    cfg->battery_sim  = true;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0) {
            print_help();

        } else if (strcmp(argv[i], "--version") == 0) {
            printf("TI-84 Emulator v1.0\n");
            exit(0);

        } else if (strcmp(argv[i], "--ui") == 0) {
            if (++i >= argc) {
                fprintf(stderr, "Error: --ui requires an argument\n");
                exit(1);
            }
            if (strcmp(argv[i], "ti84") == 0) {
                cfg->ui_model = UI_TI84;
            } else if (strcmp(argv[i], "ti84p") == 0) {
                cfg->ui_model = UI_TI84P;
            } else if (strcmp(argv[i], "ti84pse") == 0) {
                cfg->ui_model = UI_TI84PSE;
            } else {
                fprintf(stderr, "Unknown UI model: %s\n", argv[i]);
                exit(1);
            }

        } else if (strcmp(argv[i], "--sound") == 0) {
            cfg->enable_sound = true;
        } else if (strcmp(argv[i], "--no-sound") == 0) {
            cfg->enable_sound = false;

        } else if (strcmp(argv[i], "--battery") == 0) {
            cfg->battery_sim = true;
        } else if (strcmp(argv[i], "--no-battery") == 0) {
            cfg->battery_sim = false;

        } else {
            fprintf(stderr, "Unknown option: %s\n\n", argv[i]);
            print_help();
        }
    }
}

