/*
 * SPDX-License-Identifier: MIT
 *
 * Three-finger swipe direction vote. The TPS43 driver emits a direction
 * sample (INPUT_BTN_NORTH/EAST/SOUTH/WEST press + release) for every report
 * while three fingers move. Acting on the first sample picks up the jitter of
 * fingers landing, so this processor counts samples per direction and lets
 * exactly one swipe through per gesture, once a direction has `threshold`
 * samples. A gesture ends when no sample arrives for `gap-ms`.
 * Meant for the peripheral side of the trackpad's zmk,input-split.
 */

#define DT_DRV_COMPAT zmk_input_processor_swipe_vote

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <drivers/input_processor.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct swipe_vote_config {
    uint32_t threshold;
    uint32_t gap_ms;
};

struct swipe_vote_data {
    int64_t last_sample;
    uint32_t counts[4];
    bool fired;
    // Code whose release must still be let through after the fired press.
    uint16_t pending_release;
};

static int dir_index(uint16_t code) {
    switch (code) {
    case INPUT_BTN_NORTH:
        return 0;
    case INPUT_BTN_EAST:
        return 1;
    case INPUT_BTN_SOUTH:
        return 2;
    case INPUT_BTN_WEST:
        return 3;
    default:
        return -1;
    }
}

static int swipe_vote_handle_event(const struct device *dev, struct input_event *event,
                                   uint32_t param1, uint32_t param2,
                                   struct zmk_input_processor_state *state) {
    const struct swipe_vote_config *cfg = dev->config;
    struct swipe_vote_data *data = dev->data;

    if (event->type != INPUT_EV_KEY) {
        return ZMK_INPUT_PROC_CONTINUE;
    }
    int idx = dir_index(event->code);
    if (idx < 0) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    if (!event->value) {
        if (data->pending_release == event->code) {
            data->pending_release = 0;
            return ZMK_INPUT_PROC_CONTINUE;
        }
        return ZMK_INPUT_PROC_STOP;
    }

    int64_t now = k_uptime_get();
    if (now - data->last_sample > cfg->gap_ms) {
        // A new gesture.
        memset(data->counts, 0, sizeof(data->counts));
        data->fired = false;
    }
    data->last_sample = now;

    if (data->fired) {
        return ZMK_INPUT_PROC_STOP;
    }

    if (++data->counts[idx] < cfg->threshold) {
        return ZMK_INPUT_PROC_STOP;
    }

    LOG_DBG("swipe vote: direction %d wins", idx);
    data->fired = true;
    data->pending_release = event->code;
    return ZMK_INPUT_PROC_CONTINUE;
}

static const struct zmk_input_processor_driver_api swipe_vote_driver_api = {
    .handle_event = swipe_vote_handle_event,
};

#define SV_INST(n)                                                                                 \
    static const struct swipe_vote_config swipe_vote_config_##n = {                               \
        .threshold = DT_INST_PROP(n, threshold),                                                   \
        .gap_ms = DT_INST_PROP(n, gap_ms),                                                         \
    };                                                                                             \
    static struct swipe_vote_data swipe_vote_data_##n;                                             \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, &swipe_vote_data_##n, &swipe_vote_config_##n,             \
                          POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,                        \
                          &swipe_vote_driver_api);

DT_INST_FOREACH_STATUS_OKAY(SV_INST)

#endif
