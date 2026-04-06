#include "persistence.h"

static const AppState DEFAULT_STATE = {
  .target_name     = "All Lights",
  .target_selector = "all",
  .target_index    = 0,
  .brightness      = 80,
  .warmth_index    = 3,  // Soft White (index 3 in reversed array: Daylight..Candle)
  .color_index     = 0,
  .in_color_mode   = false,
  .color_hue       = 0,
  .color_saturation= 100,
  .color_name      = "",
};

void persistence_load(AppState *state) {
  *state = DEFAULT_STATE;

  if (persist_exists(PERSIST_KEY_TARGET_INDEX))
    state->target_index = persist_read_int(PERSIST_KEY_TARGET_INDEX);

  if (persist_exists(PERSIST_KEY_TARGET_NAME))
    persist_read_string(PERSIST_KEY_TARGET_NAME, state->target_name,
                        sizeof(state->target_name));

  if (persist_exists(PERSIST_KEY_TARGET_SEL))
    persist_read_string(PERSIST_KEY_TARGET_SEL, state->target_selector,
                        sizeof(state->target_selector));

  if (persist_exists(PERSIST_KEY_BRIGHTNESS))
    state->brightness = persist_read_int(PERSIST_KEY_BRIGHTNESS);

  if (persist_exists(PERSIST_KEY_WARMTH_INDEX))
    state->warmth_index = persist_read_int(PERSIST_KEY_WARMTH_INDEX);

  if (persist_exists(PERSIST_KEY_COLOR_INDEX))
    state->color_index = persist_read_int(PERSIST_KEY_COLOR_INDEX);
}

void persistence_save(const AppState *state) {
  persist_write_int(PERSIST_KEY_TARGET_INDEX, state->target_index);
  persist_write_string(PERSIST_KEY_TARGET_NAME, state->target_name);
  persist_write_string(PERSIST_KEY_TARGET_SEL, state->target_selector);
  persist_write_int(PERSIST_KEY_BRIGHTNESS, state->brightness);
  persist_write_int(PERSIST_KEY_WARMTH_INDEX, state->warmth_index);
  persist_write_int(PERSIST_KEY_COLOR_INDEX, state->color_index);
}
