#include <pebble.h>
#include "windows/main_window.h"
#include "windows/target_picker.h"
#include "windows/no_token_window.h"
#include "services/lifx_service.h"
#include "services/persistence.h"

static AppState s_state;

// ── LIFX service callback routing ─────────────────────────────────────────────

static void prv_on_target(int index, const char *name, const char *selector) {
  target_picker_add_target(index, name, selector);
}

static void prv_on_targets_done(int count) {
  target_picker_targets_done(count);
}

static void prv_on_ack(void) {
  // Optional: vibes_short_pulse() for tactile confirmation
}

static void prv_on_error(const char *message) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "LIFX: %s", message);
  target_picker_targets_done(0);
  static const uint32_t segments[] = {50, 100, 50};
  VibePattern pat = {.durations = segments, .num_segments = 3};
  vibes_enqueue_custom_pattern(pat);
}

static void prv_on_no_token(void) {
  target_picker_pop();
  no_token_window_push();
}

// ── App lifecycle ─────────────────────────────────────────────────────────────

static void prv_init(void) {
  APP_LOG(APP_LOG_LEVEL_DEBUG, "LIFX Client starting");
  persistence_load(&s_state);

  lifx_service_init((LifxCallbacks){
    .on_target       = prv_on_target,
    .on_targets_done = prv_on_targets_done,
    .on_ack          = prv_on_ack,
    .on_error        = prv_on_error,
    .on_no_token     = prv_on_no_token,
  });

  main_window_push(&s_state);
}

static void prv_deinit(void) {
  persistence_save(&s_state);
  lifx_service_deinit();
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
  return 0;
}
