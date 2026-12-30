#define DT_DRV_COMPAT zmk_behavior_toucan_display_sync

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/wpm_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/stdlib.h>

#include "display_sync.h"

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/split/central.h>
#endif

#if IS_ENABLED(CONFIG_TOUCAN_DISPLAY_SYNC) && IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
#include <zmk/events/battery_state_changed.h>
#endif
#endif

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

static int toucan_display_sync_pressed(struct zmk_behavior_binding *binding,
                                       struct zmk_behavior_binding_event event) {
    ARG_UNUSED(event);
#if IS_ENABLED(CONFIG_ZMK_DISPLAY) && !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    zmk_nice_view_gem_sync_status(binding->param1 & 0xff, binding->param2,
                                  (binding->param1 >> 8) & 0xff);
#else
    ARG_UNUSED(binding);
#endif
    return 0;
}

static const struct behavior_driver_api toucan_display_sync_driver_api = {
    .locality = BEHAVIOR_LOCALITY_CENTRAL,
    .binding_pressed = toucan_display_sync_pressed,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &toucan_display_sync_driver_api);

#if IS_ENABLED(CONFIG_TOUCAN_DISPLAY_SYNC) && IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)

static bool status_snapshot_sent[ZMK_SPLIT_CENTRAL_PERIPHERAL_COUNT];

static int toucan_display_sync_send(uint8_t source, uint32_t type, uint32_t value) {
    struct zmk_behavior_binding binding = {
        .behavior_dev = "toucan_display_sync",
        .param1 = type | ((uint32_t)source << 8),
        .param2 = value,
    };
    struct zmk_behavior_binding_event event = {
        .timestamp = k_uptime_get(),
        .source = source,
    };

    int err = zmk_split_central_invoke_behavior(source, &binding, event, true);
    if (err < 0 && err != -ENODEV && err != -ENOTCONN) {
        LOG_ERR("Failed to sync display status to split peripheral %u (%d)", source, err);
    }

    return err;
}

static void toucan_display_sync_broadcast(uint32_t type, uint32_t value) {
    for (uint8_t source = 0; source < ZMK_SPLIT_CENTRAL_PERIPHERAL_COUNT; source++) {
        toucan_display_sync_send(source, type, value);
    }
}

static uint32_t toucan_display_output_state(void) {
    const struct zmk_endpoint_instance endpoint = zmk_endpoints_selected();
    uint32_t value = endpoint.transport & 0xff;
    value |= ((uint32_t)zmk_ble_active_profile_index() & 0xff) << 8;
    value |= (uint32_t)zmk_ble_active_profile_is_connected() << 16;
    value |= (uint32_t)!zmk_ble_active_profile_is_open() << 17;
    return value;
}

static void toucan_display_sync_snapshot(void) {
    toucan_display_sync_broadcast(TOUCAN_DISPLAY_SYNC_LAYER, zmk_keymap_highest_layer_active());
    toucan_display_sync_broadcast(TOUCAN_DISPLAY_SYNC_OUTPUT, toucan_display_output_state());
#if IS_ENABLED(CONFIG_ZMK_WPM)
    toucan_display_sync_broadcast(TOUCAN_DISPLAY_SYNC_WPM, zmk_wpm_get_state());
#endif
#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
    for (uint8_t source = 0; source < ZMK_SPLIT_CENTRAL_PERIPHERAL_COUNT; source++) {
        uint8_t level;
        int err = zmk_split_central_get_peripheral_battery_level(source, &level);
        if (err < 0) {
            LOG_ERR("Failed to read split peripheral %u battery level (%d)", source, err);
            continue;
        }
        toucan_display_sync_broadcast(TOUCAN_DISPLAY_SYNC_BATTERY,
                                      ((uint32_t)source << 8) | level);
    }
#endif
}

static int toucan_display_sync_event_handler(const zmk_event_t *eh) {
    if (as_zmk_layer_state_changed(eh) != NULL) {
        toucan_display_sync_broadcast(TOUCAN_DISPLAY_SYNC_LAYER,
                                      zmk_keymap_highest_layer_active());
    } else if (as_zmk_endpoint_changed(eh) != NULL ||
               as_zmk_ble_active_profile_changed(eh) != NULL) {
        toucan_display_sync_broadcast(TOUCAN_DISPLAY_SYNC_OUTPUT, toucan_display_output_state());
    } else if (as_zmk_wpm_state_changed(eh) != NULL) {
#if IS_ENABLED(CONFIG_ZMK_WPM)
        const struct zmk_wpm_state_changed *ev = as_zmk_wpm_state_changed(eh);
        toucan_display_sync_broadcast(TOUCAN_DISPLAY_SYNC_WPM, ev->state);
#endif
    }
#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
    else if (as_zmk_peripheral_battery_state_changed(eh) != NULL) {
        const struct zmk_peripheral_battery_state_changed *ev =
            as_zmk_peripheral_battery_state_changed(eh);
        if (ev->source < ARRAY_SIZE(status_snapshot_sent) && !status_snapshot_sent[ev->source]) {
            status_snapshot_sent[ev->source] = true;
            toucan_display_sync_snapshot();
        }
        toucan_display_sync_broadcast(TOUCAN_DISPLAY_SYNC_BATTERY,
                                      ((uint32_t)ev->source << 8) | ev->state_of_charge);
    }
#endif
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(toucan_display_sync_listener, toucan_display_sync_event_handler);
ZMK_SUBSCRIPTION(toucan_display_sync_listener, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(toucan_display_sync_listener, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(toucan_display_sync_listener, zmk_ble_active_profile_changed);
#if IS_ENABLED(CONFIG_ZMK_WPM)
ZMK_SUBSCRIPTION(toucan_display_sync_listener, zmk_wpm_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
ZMK_SUBSCRIPTION(toucan_display_sync_listener, zmk_peripheral_battery_state_changed);
#endif

#endif
