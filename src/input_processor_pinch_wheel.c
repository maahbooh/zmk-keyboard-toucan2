/*
 * SPDX-License-Identifier: MIT
 *
 * Turns the trackpad's pinch (zoom) deltas into Ctrl + mouse wheel, which is
 * what a Linux touchpad pinch looks like to applications: browsers and maps
 * zoom the content under the pointer instead of the whole page or desktop.
 */

#define DT_DRV_COMPAT zmk_input_processor_pinch_wheel

#include <stdlib.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <drivers/input_processor.h>
#include <zmk/behavior.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct pinch_wheel_config {
    uint16_t event_code;
    int32_t sensitivity;
    uint32_t release_ms;
    int32_t start_distance;
    struct zmk_behavior_binding modifier;
};

struct pinch_wheel_data {
    const struct device *dev;
    struct k_work_delayable release_work;
    int32_t remainder;
    bool held;
};

static void pinch_wheel_release(struct k_work *work) {
    struct k_work_delayable *dwork = k_work_delayable_from_work(work);
    struct pinch_wheel_data *data = CONTAINER_OF(dwork, struct pinch_wheel_data, release_work);
    const struct pinch_wheel_config *cfg = data->dev->config;

    data->remainder = 0;
    if (!data->held) {
        return;
    }
    struct zmk_behavior_binding binding = cfg->modifier;
    struct zmk_behavior_binding_event bev = {.position = INT32_MAX,
                                             .timestamp = k_uptime_get()};
    zmk_behavior_invoke_binding(&binding, bev, false);
    data->held = false;
}

static int pinch_wheel_handle_event(const struct device *dev, struct input_event *event,
                                    uint32_t param1, uint32_t param2,
                                    struct zmk_input_processor_state *state) {
    const struct pinch_wheel_config *cfg = dev->config;
    struct pinch_wheel_data *data = dev->data;

    if (event->type != INPUT_EV_REL || event->code != cfg->event_code) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    k_work_reschedule(&data->release_work, K_MSEC(cfg->release_ms));

    if (!data->held) {
        // Only a real pinch presses the modifier: the small zoom readings the
        // chip makes while three fingers land must not leave a stray Ctrl
        // that spoils a swipe shortcut. Press it once the pinch has moved
        // `start-distance`, and let this sample only start the wheel, so the
        // modifier reaches the host before any wheel.
        data->remainder += event->value;
        if (abs(data->remainder) < cfg->start_distance) {
            return ZMK_INPUT_PROC_STOP;
        }
        struct zmk_behavior_binding binding = cfg->modifier;
        struct zmk_behavior_binding_event bev = {.position = INT32_MAX,
                                                 .timestamp = k_uptime_get()};
        zmk_behavior_invoke_binding(&binding, bev, true);
        data->held = true;
        data->remainder = 0;
        return ZMK_INPUT_PROC_STOP;
    }

    data->remainder += event->value;
    int32_t steps = data->remainder / cfg->sensitivity;
    data->remainder %= cfg->sensitivity;
    if (steps == 0) {
        return ZMK_INPUT_PROC_STOP;
    }

    event->code = INPUT_REL_WHEEL;
    event->value = steps;
    return ZMK_INPUT_PROC_CONTINUE;
}

static int pinch_wheel_init(const struct device *dev) {
    struct pinch_wheel_data *data = dev->data;
    data->dev = dev;
    k_work_init_delayable(&data->release_work, pinch_wheel_release);
    return 0;
}

static const struct zmk_input_processor_driver_api pinch_wheel_driver_api = {
    .handle_event = pinch_wheel_handle_event,
};

#define PW_BINDING(n)                                                                              \
    {                                                                                              \
        .behavior_dev = DEVICE_DT_NAME(DT_INST_PHANDLE_BY_IDX(n, bindings, 0)),                  \
        .param1 = COND_CODE_0(DT_INST_PHA_HAS_CELL_AT_IDX(n, bindings, 0, param1), (0),          \
                              (DT_INST_PHA_BY_IDX(n, bindings, 0, param1))),                      \
        .param2 = COND_CODE_0(DT_INST_PHA_HAS_CELL_AT_IDX(n, bindings, 0, param2), (0),          \
                              (DT_INST_PHA_BY_IDX(n, bindings, 0, param2))),                      \
    }

#define PW_INST(n)                                                                                 \
    static const struct pinch_wheel_config pinch_wheel_config_##n = {                             \
        .event_code = DT_INST_PROP(n, event_code),                                                 \
        .sensitivity = DT_INST_PROP(n, sensitivity),                                               \
        .release_ms = DT_INST_PROP(n, release_ms),                                                 \
        .start_distance = DT_INST_PROP(n, start_distance),                                         \
        .modifier = PW_BINDING(n),                                                                 \
    };                                                                                             \
    static struct pinch_wheel_data pinch_wheel_data_##n;                                           \
    DEVICE_DT_INST_DEFINE(n, pinch_wheel_init, NULL, &pinch_wheel_data_##n,                        \
                          &pinch_wheel_config_##n, POST_KERNEL,                                    \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &pinch_wheel_driver_api);

DT_INST_FOREACH_STATUS_OKAY(PW_INST)

#endif
