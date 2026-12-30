#ifndef SONIXFLASHER_CLI_H
#define SONIXFLASHER_CLI_H

#include "types.h"

typedef struct {
  const char *name;
  uint16_t vid;
  uint16_t pid;
} known_device_t;

extern const known_device_t KNOWN_DEVICES[];
extern const size_t KNOWN_DEVICES_COUNT;

typedef enum {
  CLI_MODE_FLASH,     /* default: flash a firmware/jumploader file */
  CLI_MODE_USER_MODE, /* -u: reboot a stuck-in-bootloader device to user mode */
  CLI_MODE_INFO,      /* -i: print chip/security-level info, no flashing */
  CLI_MODE_REBOOT,    /* -r without --file: request bootloader reboot only */
} cli_mode_t;

typedef struct {
  cli_mode_t mode;
  flash_config_t flash;
  reboot_config_t reboot;
  uint16_t vid;
  uint16_t pid;
  uint8_t interface_number;
  bool verbose;
} cli_args_t;

bool cli_parse(int argc, char *argv[], cli_args_t *args);
void cli_print_version(void);
void cli_print_usage(const char *prog_name);
void cli_print_devices(void);
void cli_print_connected_devices(void);

#endif /* SONIXFLASHER_CLI_H */
