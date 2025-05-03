#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

/** Supported UI skins */
typedef enum {
    UI_TI84,
    UI_TI84P,
    UI_TI84PSE
} ui_model_t;

/** Global config structure */
typedef struct {
    ui_model_t ui_model;    /**< which UI to render */
    bool       enable_sound;/**< click sounds on/off */
    bool       battery_sim; /**< simulate battery drain */
} config_t;

/** Print usage/help and exit(0) */
void print_help(void);
/** Parse argc/argv into `cfg`; exits on --help or parse error */
void parse_args(int argc, char *argv[], config_t *cfg);

#endif // CONFIG_H

