#pragma once

#include <stdint.h>

enum toucan_display_sync_type {
    TOUCAN_DISPLAY_SYNC_LAYER = 1,
    TOUCAN_DISPLAY_SYNC_LAYER_LABEL,
    TOUCAN_DISPLAY_SYNC_OUTPUT,
    TOUCAN_DISPLAY_SYNC_WPM,
    TOUCAN_DISPLAY_SYNC_BATTERY,
};

void zmk_nice_view_gem_sync_status(uint32_t type, uint32_t value, uint8_t target_source,
                                   uint8_t segment);
