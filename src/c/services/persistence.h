#pragma once
#include <pebble.h>

#define PERSIST_KEY_TARGET_NAME   1
#define PERSIST_KEY_TARGET_SEL    2
#define PERSIST_KEY_TARGET_INDEX  3
#define PERSIST_KEY_BRIGHTNESS    4
#define PERSIST_KEY_WARMTH_INDEX  5
#define PERSIST_KEY_COLOR_INDEX   6

#define TARGET_NAME_LEN     32
#define TARGET_SELECTOR_LEN 64

typedef struct {
  char target_name[TARGET_NAME_LEN];
  char target_selector[TARGET_SELECTOR_LEN];
  int  target_index;
  int  brightness;    // 0-100
  int  warmth_index;  // 0-(NUM_WARMTH_PRESETS-1), higher = warmer
  int  color_index;   // 0-(NUM_COLOR_PRESETS-1)
  // Color mode (runtime only, not persisted)
  bool in_color_mode;
  int  color_hue;         // degrees, 0-360
  int  color_saturation;  // percent, 0-100
  char color_name[16];
} AppState;

void persistence_load(AppState *state);
void persistence_save(const AppState *state);
