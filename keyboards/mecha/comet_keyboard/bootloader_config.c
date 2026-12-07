// Copyright 2026 Mecha Systems
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H

// Bootloader configuration area (BCA) of the ROM bootloader, at 0x3C0 (MCXC243
// reference manual, section 13.3.2, table 13-3).

// NXP default IDs. Replace them with the assigned bootloader VID and PID.
#define BCA_USB_VID 0x15A2
#define BCA_USB_PID 0x0073

// Only USB (bit 4), the interface used for flashing. With SPI enabled, spurious
// data on its pins can make the ROM select SPI and shut down USB (ERR009457).
#define BCA_ENABLED_PERIPHERALS (1 << 4)

// 2 s instead of the ROM default of 5 s. The ROM starts the firmware when no
// host has communicated with it by then, as after the reset that ends flashing.
#define BCA_PERIPHERAL_DETECTION_TIMEOUT_MS 2000

// A field with all bits set keeps the ROM default.
#define BCA_DEFAULT_U8 0xFF

#define BCA_USB_STRING(name, str)                           \
    static const struct {                                   \
        uint8_t  bLength;                                   \
        uint8_t  bDescriptorType;                           \
        uint16_t bString[sizeof(str) / sizeof(str[0]) - 1]; \
    } __attribute__((packed)) name = {sizeof(name), 0x03, str}

static const uint8_t bca_usb_language_ids[] = {4, 0x03, 0x09, 0x04};
BCA_USB_STRING(bca_usb_manufacturer, u"Mecha Systems");
BCA_USB_STRING(bca_usb_product, u"Comet Keyboard Bootloader");
BCA_USB_STRING(bca_usb_serial, u"0");

static const uint8_t *const bca_usb_string_table[] = {
    bca_usb_language_ids,
    (const uint8_t *)&bca_usb_manufacturer,
    (const uint8_t *)&bca_usb_product,
    (const uint8_t *)&bca_usb_serial,
};

static const uint8_t bca_usb_string_sizes[] = {
    sizeof(bca_usb_language_ids),
    sizeof(bca_usb_manufacturer),
    sizeof(bca_usb_product),
    sizeof(bca_usb_serial),
};

// String table pointed to by usbStringsPointer (reference manual section
// 13.4.3.2, g_languages)
static const struct {
    const uint8_t *language_ids;
    uint8_t        language_ids_size;
    struct {
        uint16_t              language_id;
        const uint8_t *const *strings;
        const uint8_t        *string_sizes;
    } language;
} bca_usb_strings = {
    .language_ids      = bca_usb_language_ids,
    .language_ids_size = sizeof(bca_usb_language_ids),
    .language =
        {
            .language_id  = 0x0409,
            .strings      = bca_usb_string_table,
            .string_sizes = bca_usb_string_sizes,
        },
};

typedef struct __attribute__((packed)) {
    uint8_t     tag[4];
    uint8_t     reserved_04[12];
    uint8_t     enabled_peripherals;
    uint8_t     i2c_slave_address;
    uint16_t    peripheral_detection_timeout;
    uint16_t    usb_vid;
    uint16_t    usb_pid;
    const void *usb_strings;
    uint8_t     clock_flags;
    uint8_t     clock_divider;
    uint8_t     reserved_1e[34];
} bootloader_config_t;

_Static_assert(sizeof(bootloader_config_t) == 0x40, "BCA size");
_Static_assert(offsetof(bootloader_config_t, enabled_peripherals) == 0x10, "BCA enabledPeripherals offset");
_Static_assert(offsetof(bootloader_config_t, usb_vid) == 0x14, "BCA usbVid offset");
_Static_assert(offsetof(bootloader_config_t, usb_strings) == 0x18, "BCA usbStringsPointer offset");
_Static_assert(offsetof(bootloader_config_t, clock_flags) == 0x1C, "BCA clockFlags offset");

__attribute__((section(".bootloader_config"), used)) static const bootloader_config_t bootloader_config = {
    .tag                          = {'k', 'c', 'f', 'g'},
    .reserved_04                  = {[0 ... 11] = BCA_DEFAULT_U8},
    .enabled_peripherals          = BCA_ENABLED_PERIPHERALS,
    .i2c_slave_address            = BCA_DEFAULT_U8,
    .peripheral_detection_timeout = BCA_PERIPHERAL_DETECTION_TIMEOUT_MS,
    .usb_vid                      = BCA_USB_VID,
    .usb_pid                      = BCA_USB_PID,
    .usb_strings                  = &bca_usb_strings,
    .clock_flags                  = BCA_DEFAULT_U8,
    .clock_divider                = BCA_DEFAULT_U8,
    .reserved_1e                  = {[0 ... 33] = BCA_DEFAULT_U8},
};
