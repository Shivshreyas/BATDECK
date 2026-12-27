#pragma once

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void ui_init(void);
bool ui_standalone_sleep(void);
/* Plays the boot screen over the deck, then shows the keys; call once, after ui_init. */
void ui_boot_start(void);
/* The firmware version the about sheet shows; call before ui_init. */
void ui_set_firmware_version(const char *version);
/* Shows one of the four screens: 0 keys, 1 agents, 2 mixer, 3 status. */
void ui_show_view(int index);
void ui_set_page_position(int index,int count);
void ui_restore_key_theme(int theme); /* before ui_init */
int ui_take_key_theme_to_save(void); /* -1 when unchanged */
void ui_restore_layout(int classic);
int ui_take_layout_to_save(void);

/* Read-only USB diagnostics: writes a JSON-ish summary of the current
 * screen and its main labels. Caller must hold the LVGL display lock.
 * Returns 0 on success, negative on truncation/being busy. */
int ui_debug_visible_text(char *out, size_t out_size);

#ifdef __cplusplus
}
#endif
