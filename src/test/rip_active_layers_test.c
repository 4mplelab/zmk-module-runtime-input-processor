/*
 * Copyright (c) 2026 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

/**
 * @file rip_active_layers_test.c
 *
 * CONFIG_ZMK_RUNTIME_INPUT_PROCESSOR_ACTIVE_LAYERS_TOP: active-layers is
 * matched against the highest active layer, and a layer held by a
 * temp-layer (auto mouse layer) is skipped unless it is selected itself.
 * Layers of tests/active-layers-top/native_sim.keymap: 0 default, 1, 2.
 */

#include <zephyr/init.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include <zmk/keymap.h>
#include <zmk/pointing/input_processor_runtime.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define EXPECT(cond, what)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            LOG_ERR("FAIL: rip_active_layers_top %s", what);                                       \
            return -EINVAL;                                                                        \
        }                                                                                          \
    } while (0)

static int test_active_layers_top(void) {
    const struct device *dev = zmk_input_processor_runtime_find_by_name("default");
    EXPECT(dev != NULL, "processor");
    bool (*active)(uint32_t) = zmk_input_processor_runtime_test_active_for_layers;

    // Only the default layer is on.
    EXPECT(active(0), "mask 0 is every layer");
    EXPECT(active(BIT(0)), "default layer selected, on default");
    EXPECT(!active(BIT(1)), "layer 1 selected, on default");

    // Layer 1 on top of the default layer: the default layer no longer counts.
    zmk_keymap_layer_activate(1, false);
    EXPECT(!active(BIT(0)), "default layer selected, on layer 1");
    EXPECT(active(BIT(1)), "layer 1 selected, on layer 1");
    EXPECT(active(BIT(0) | BIT(1)), "default and layer 1 selected, on layer 1");
    zmk_keymap_layer_deactivate(1, false);

    // The auto mouse layer (2) is skipped: still the default layer.
    EXPECT(zmk_input_processor_runtime_test_hold_temp_layer(dev, 2, true) == 0, "hold temp layer");
    EXPECT(active(BIT(0)), "default layer selected, auto mouse layer on");
    EXPECT(active(BIT(2)), "auto mouse layer selected, auto mouse layer on");
    EXPECT(!active(BIT(1)), "layer 1 selected, auto mouse layer on");
    // A layer pressed under the auto mouse layer decides.
    zmk_keymap_layer_activate(1, false);
    EXPECT(!active(BIT(0)), "default layer selected, layer 1 under auto mouse layer");
    EXPECT(active(BIT(1)), "layer 1 selected, layer 1 under auto mouse layer");
    zmk_keymap_layer_deactivate(1, false);
    zmk_input_processor_runtime_test_hold_temp_layer(dev, 2, false);

    // Layer 2 turned on by a key (not the auto mouse layer) is not skipped.
    zmk_keymap_layer_activate(2, false);
    EXPECT(!active(BIT(0)), "default layer selected, layer 2 by a key");
    zmk_keymap_layer_deactivate(2, false);

    LOG_INF("PASS: rip_active_layers_top");
    return 0;
}

static int rip_active_layers_test_init(void) {
    test_active_layers_top();
    return 0;
}
SYS_INIT(rip_active_layers_test_init, APPLICATION, 99);
