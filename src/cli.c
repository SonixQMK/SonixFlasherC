#include "cli.h"
#include "config.h"
#include "device.h"
#include "log.h"
#include "usb_device.h"
#include <getopt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool parse_interface_number(const char *str, uint8_t *interface_number) {
  if (!str || !interface_number)
    return false;

  if (str[0] == '-') {
    log_error("Invalid interface number: %s (expected 0-255)", str);
    return false;
  }

  char *end;
  unsigned long value = strtoul(str, &end, 0);
  if (end == str || *end != '\0' || value > UINT8_MAX) {
    log_error("Invalid interface number: %s (expected 0-255)", str);
    return false;
  }

  *interface_number = (uint8_t)value;
  return true;
}

static int parse_vid_pid(const char *str, uint16_t *vid, uint16_t *pid) {
  if (!str || !vid || !pid)
    return -1;

  char *end;
  unsigned long parsed_vid = strtoul(str, &end, 16);

  if (end == str || (*end != '/' && *end != ':')) {
    log_error("Invalid VID/PID format: %s (expected XXXX/XXXX)", str);
    return -1;
  }

  char *pid_start = end + 1;
  unsigned long parsed_pid = strtoul(pid_start, &end, 16);

  if (end == pid_start || *end != '\0') {
    log_error("Invalid VID/PID format: %s (expected XXXX/XXXX)", str);
    return -1;
  }

  if (parsed_vid > UINT16_MAX || parsed_pid > UINT16_MAX) {
    log_error("Invalid VID/PID value: %s", str);
    return -1;
  }

  *vid = (uint16_t)parsed_vid;
  *pid = (uint16_t)parsed_pid;

  return 0;
}

static bool parse_reboot_type(const char *str, const char **type) {
  if (!str || !type)
    return false;

  if (strcmp(str, "sonix") == 0 || strcmp(str, "evision") == 0 ||
      strcmp(str, "hfd") == 0) {
    *type = str;
    return true;
  }

  log_error("Invalid reboot type: %s (expected sonix, evision, or hfd)", str);
  return false;
}

const known_device_t KNOWN_DEVICES[] = {
    {"SONIX SN32F22X", VID_SONIX, PID_SN32F22X},
    {"SONIX SN32F23X", VID_SONIX, PID_SN32F23X},
    {"SONIX SN32F24X", VID_SONIX, PID_SN32F24X},
    {"SONIX SN32F24XB", VID_SONIX, PID_SN32F24XB},
    {"SONIX SN32F24XC", VID_SONIX, PID_SN32F24XC},
    {"SONIX SN32F26X", VID_SONIX, PID_SN32F26X},
    {"SONIX SN32F28X", VID_SONIX, PID_SN32F28X},
    {"SONIX SN32F29X", VID_SONIX, PID_SN32F29X},
    {"SONIX SN34F28X", VID_SONIX, PID_SN34F28X},
    {"SONIX SN32F24XD", VID_SONIX, PID_SN32F24XD},
};

const size_t KNOWN_DEVICES_COUNT =
    sizeof(KNOWN_DEVICES) / sizeof(KNOWN_DEVICES[0]);

void cli_print_devices(void) {
  printf("Supported devices:\n");
  printf("+-----------------+-------+-------+\n");
  printf("| Device          | VID   | PID   |\n");
  printf("+-----------------+-------+-------+\n");

  for (size_t i = 0; i < KNOWN_DEVICES_COUNT; i++) {
    printf("| %-15s | %04x  | %04x  |\n", KNOWN_DEVICES[i].name,
           KNOWN_DEVICES[i].vid, KNOWN_DEVICES[i].pid);
  }

  printf("+-----------------+-------+-------+\n");
}

void cli_print_connected_devices(void) {
  printf("Scanning for connected Sonix devices...\n\n");

  if (!usb_device_init()) {
    log_error("USB initialization failed");
    return;
  }

  bool any_found = false;

  printf("+-----------------+-------+-------+\n");
  printf("| Device          | VID   | PID   |\n");
  printf("+-----------------+-------+-------+\n");

  for (size_t i = 0; i < KNOWN_DEVICES_COUNT; i++) {
    if (usb_device_is_present(KNOWN_DEVICES[i].vid, KNOWN_DEVICES[i].pid)) {
      printf("| %-15s | %04x  | %04x  |\n", KNOWN_DEVICES[i].name,
             KNOWN_DEVICES[i].vid, KNOWN_DEVICES[i].pid);
      any_found = true;
    }
  }

  printf("+-----------------+-------+-------+\n");

  if (!any_found) {
    printf("\nNo supported devices found.\n");
    printf("If your device is in normal mode (not bootloader), it may not "
           "be detectable.\n");
    printf("Try requesting a reboot with -r <type> once connected.\n");
  }

  usb_device_exit();
}

void cli_print_version(void) { printf("%s %s\n", APP_NAME, APP_VERSION); }

void cli_print_usage(const char *prog_name) {
  if (!prog_name)
    prog_name = APP_NAME;

  printf("Usage: %s [OPTIONS]\n", prog_name);
  printf("\n");
  printf("Options:\n");
  printf("  -v, --vid-pid VID/PID    Device VID/PID (required)\n");
  printf("  -f, --file PATH          Firmware file path (required to flash)\n");
  printf("  -o, --offset ADDR        Flash offset (default: 0)\n");
  printf("  -j, --jumploader         Flash jumploader instead of firmware\n");
  printf("  -r, --reboot TYPE        Request reboot before flashing "
         "(sonix/evision/hfd default: sonix)\n");
  printf("  -R, --reboot-only TYPE   Send reboot command and exit without flashing\n");
  printf("  -I, --interface NUMBER   HID interface number (default: 0)\n");
  printf("  -k, --no-offset-check    Skip offset validation for SN32F26X\n");
  printf("  -u, --user-mode          Reboot a device stuck in bootloader "
         "back to user mode (no file needed)\n");
  printf("  -i, --info               Print device/chip info and exit "
         "(no file needed)\n");
  printf("  -d, --debug              Enable debug output\n");
  printf("  -l, --list-devices       List supported devices\n");
  printf("  -c, --list-connected     Scan and list connected Sonix devices\n");
  printf("  -V, --version            Print version\n");
  printf("  -h, --help               Print this help\n");
  printf("\n");
  printf("Examples:\n");
  printf("  %s -v 0c45/7040 -f firmware.bin\n", prog_name);
  printf("  %s -v 0c45/7040 -f bootloader.bin -j -o 0x200\n", prog_name);
  printf("  %s -v 0c45/7010 -f firmware.bin -r sonix\n", prog_name);
  printf("  %s -v 0c45/7040 -u\n", prog_name);
  printf("  %s -v 0c45/7040 -i\n", prog_name);
  printf("  %s -v 0c45/8006 -I 2 -R hfd\n", prog_name);
}

bool cli_parse(int argc, char *argv[], cli_args_t *args) {
  if (!args)
    return false;

  /* Initialize defaults */
  memset(args, 0, sizeof(cli_args_t));
  args->mode = CLI_MODE_FLASH;
  args->flash.offset = 0;

  static struct option opts[] = {{"vid-pid", required_argument, NULL, 'v'},
                                 {"file", required_argument, NULL, 'f'},
                                 {"offset", required_argument, NULL, 'o'},
                                 {"jumploader", no_argument, NULL, 'j'},
                                 {"reboot", no_argument, NULL, 'r'},
                                 {"reboot-only", required_argument, NULL, 'R'},
                                 {"interface", required_argument, NULL, 'I'},
                                 {"no-offset-check", no_argument, NULL, 'k'},
                                 {"user-mode", no_argument, NULL, 'u'},
                                 {"info", no_argument, NULL, 'i'},
                                 {"debug", no_argument, NULL, 'd'},
                                 {"list-devices", no_argument, NULL, 'l'},
                                 {"list-connected", no_argument, NULL, 'c'},
                                 {"version", no_argument, NULL, 'V'},
                                 {"help", no_argument, NULL, 'h'},
                                 {NULL, 0, NULL, 0}};

  int c, idx = 0;
  while ((c = getopt_long(argc, argv, "v:f:o:jrR:I:kuid?lcVh", opts, &idx)) != -1) {
    switch (c) {
    case 'v':
      if (parse_vid_pid(optarg, &args->vid, &args->pid) != 0)
        return false;
      break;

    case 'f':
      if (args->mode == CLI_MODE_REBOOT) {
        log_error("--file cannot be combined with --reboot-only");
        return false;
      }
      args->flash.file_path = optarg;
      break;

    case 'o':
      args->flash.offset = (uint32_t)strtoul(optarg, NULL, 0);
      break;

    case 'j':
      args->flash.is_jumploader = true;
      break;

    case 'r':
      if (args->mode == CLI_MODE_REBOOT) {
        log_error("--reboot cannot be combined with --reboot-only");
        return false;
      }
      args->reboot.requested = true;
      args->reboot.type = "sonix";

      if (optind < argc && argv[optind][0] != '-') {
        if (!parse_reboot_type(argv[optind], &args->reboot.type))
          return false;

        optind++;
      }
      break;

    case 'R':
      if (args->mode != CLI_MODE_FLASH || args->flash.file_path) {
        log_error("--reboot-only cannot be combined with another operation");
        return false;
      }
      if (!parse_reboot_type(optarg, &args->reboot.type))
        return false;
      args->mode = CLI_MODE_REBOOT;
      break;

    case 'I':
      if (!parse_interface_number(optarg, &args->interface_number))
        return false;
      break;

    case 'k':
      args->flash.skip_offset_check = true;
      break;

    case 'u':
      if (args->mode == CLI_MODE_REBOOT) {
        log_error("--user-mode cannot be combined with --reboot-only");
        return false;
      }
      args->mode = CLI_MODE_USER_MODE;
      break;

    case 'i':
      if (args->mode == CLI_MODE_REBOOT) {
        log_error("--info cannot be combined with --reboot-only");
        return false;
      }
      args->mode = CLI_MODE_INFO;
      break;

    case 'd':
      args->verbose = true;
      break;

    case 'l':
      cli_print_devices();
      exit(0);
      break;

    case 'c':
      cli_print_connected_devices();
      exit(0);
      break;

    case 'V':
      cli_print_version();
      exit(0);
      break;

    case 'h':
    case '?':
    default:
      cli_print_usage(argv[0]);
      exit(c == 'h' ? 0 : 1);
    }
  }

  /* VID/PID always required regardless of mode */
  if (args->vid == 0 || args->pid == 0) {
    log_error("Missing or invalid VID/PID");
    return false;
  }

  if (args->mode == CLI_MODE_REBOOT &&
      (args->reboot.requested || args->flash.file_path ||
       args->flash.is_jumploader || args->flash.offset != 0 ||
       args->flash.skip_offset_check)) {
    log_error("--reboot-only cannot be combined with flashing options");
    return false;
  }

  /* -u and -i are mutually exclusive with each other and with flashing */
  if (args->mode == CLI_MODE_USER_MODE && args->flash.file_path) {
    log_warn("Ignoring -f/--file: not needed for -u/--user-mode");
  }

  if (args->mode == CLI_MODE_INFO && args->flash.file_path) {
    log_warn("Ignoring -f/--file: not needed for -i/--info");
  }

  /* -f only required when actually flashing */
  if (args->mode == CLI_MODE_FLASH && !args->flash.file_path) {
    log_error("Missing firmware file path (-f/--file)");
    return false;
  }

  return true;
}
