#include <stddef.h>
#include <stdint.h>

uint32_t flex_mac_is_native(void) {
    return 0u;
}

void flex_mac_install(void) {}

void flex_mac_ensure_menubar(void) {}

void flex_mac_sync_state(uint32_t flags) {
    (void)flags;
}

int32_t flex_mac_wake_fd(void) {
    return -1;
}

void flex_mac_drain_wake(void) {}

int32_t flex_mac_take_cmd(void) {
    return -1;
}

uint32_t flex_mac_take_right_click(double *out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 0u;
}

int32_t flex_mac_popup_context_menu(double x,
                                    double y,
                                    uint32_t pane_code,
                                    uint32_t flags,
                                    const uint8_t *header_utf8,
                                    size_t header_len,
                                    const uint8_t *jump_utf8,
                                    size_t jump_len) {
    (void)x;
    (void)y;
    (void)pane_code;
    (void)flags;
    (void)header_utf8;
    (void)header_len;
    (void)jump_utf8;
    (void)jump_len;
    return -1;
}
