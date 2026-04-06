#pragma once
#include <pebble.h>
#include "../services/persistence.h"

// Push the target picker onto the window stack.
void target_picker_push(AppState *state);

// Called from the LIFX service callback (routed through main.c).
// Safe to call even if the picker is not currently open.
void target_picker_add_target(int index, const char *name, const char *selector);
void target_picker_targets_done(int count);
void target_picker_pop(void);
