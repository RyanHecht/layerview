/*
 * layerview host layers: the host switches layers over Raw HID.
 *
 * Report: [0xF3, op, layer_index]   op: 1 = activate, 0 = deactivate
 * (a leading 0x00 report id is tolerated). The default layer (index 0) is
 * never touched. Layer state changes are reported back by whatever notifier
 * is installed (e.g. KeyPeek's 0xFF layer packets).
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zmk/event_manager.h>
#include <zmk/keymap.h>
#include <raw_hid/events.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define LAYERVIEW_LAYER_MARKER 0xF3

static int layerview_host_layers_listener(const zmk_event_t *eh) {
    struct raw_hid_received_event *ev = as_raw_hid_received_event(eh);
    if (ev == NULL || ev->length < 3) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    const uint8_t *d = ev->data;
    uint8_t len = ev->length;
    if (len >= 4 && d[0] == 0x00 && d[1] == LAYERVIEW_LAYER_MARKER) {
        d++;
        len--;
    }
    if (d[0] != LAYERVIEW_LAYER_MARKER) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    uint8_t op = d[1], index = d[2];
    if (index == 0) {
        return ZMK_EV_EVENT_HANDLED;
    }
    zmk_keymap_layer_id_t layer = zmk_keymap_layer_index_to_id(index);
    if (layer == ZMK_KEYMAP_LAYER_ID_INVAL) {
        LOG_WRN("layerview: no layer at index %d", index);
        return ZMK_EV_EVENT_HANDLED;
    }
    int err = op ? zmk_keymap_layer_activate(layer) : zmk_keymap_layer_deactivate(layer);
    if (err < 0) {
        LOG_WRN("layerview: layer %d op %d failed: %d", index, op, err);
    }
    return ZMK_EV_EVENT_HANDLED;
}

ZMK_LISTENER(layerview_host_layers, layerview_host_layers_listener);
ZMK_SUBSCRIPTION(layerview_host_layers, raw_hid_received_event);
