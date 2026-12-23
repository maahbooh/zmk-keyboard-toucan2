target_sources_ifdef(CONFIG_ZMK_INPUT_PROCESSOR_TAP_DRAG app PRIVATE
    src/input_processor_tap_drag.c
)

target_sources_ifdef(CONFIG_ZMK_INPUT_PROCESSOR_PINCH_WHEEL app PRIVATE
    src/input_processor_pinch_wheel.c
)
