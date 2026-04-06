#include "target_picker.h"
#include "../services/lifx_service.h"

#define MAX_TARGETS 32

// ── State ─────────────────────────────────────────────────────────────────────

typedef struct {
  char name[TARGET_NAME_LEN];
  char selector[TARGET_SELECTOR_LEN];
} Target;

static Window    *s_window = NULL;
static MenuLayer *s_menu_layer;
static TextLayer *s_status_layer;
static AppState  *s_state;

static Target s_targets[MAX_TARGETS];
static int    s_target_count = 0;
static bool   s_loading = true;

// ── MenuLayer callbacks ───────────────────────────────────────────────────────

static uint16_t prv_get_num_rows(MenuLayer *layer, uint16_t section_index,
                                 void *context) {
  return s_loading ? 0 : (uint16_t)s_target_count;
}

static void prv_draw_row(GContext *ctx, const Layer *cell_layer,
                         MenuIndex *cell_index, void *context) {
  if (cell_index->row >= (uint16_t)s_target_count) return;
  menu_cell_basic_draw(ctx, cell_layer,
                       s_targets[cell_index->row].name, NULL, NULL);
}

static int16_t prv_get_cell_height(MenuLayer *layer, MenuIndex *cell_index,
                                   void *context) {
  return 36;
}

static void prv_select_click(MenuLayer *layer, MenuIndex *cell_index,
                             void *context) {
  if (cell_index->row >= (uint16_t)s_target_count) return;

  Target *t = &s_targets[cell_index->row];
  strncpy(s_state->target_name,     t->name,     TARGET_NAME_LEN - 1);
  strncpy(s_state->target_selector, t->selector, TARGET_SELECTOR_LEN - 1);
  s_state->target_name[TARGET_NAME_LEN - 1]         = '\0';
  s_state->target_selector[TARGET_SELECTOR_LEN - 1] = '\0';
  s_state->target_index = (int)cell_index->row;

  window_stack_pop(true);  // back to main window
}

// ── Window lifecycle ──────────────────────────────────────────────────────────

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  // Status text shown while loading or on error
  s_status_layer = text_layer_create(
    GRect(8, bounds.size.h / 2 - 24, bounds.size.w - 16, 48));
  text_layer_set_text(s_status_layer, "Loading...");
  text_layer_set_text_alignment(s_status_layer, GTextAlignmentCenter);
  text_layer_set_overflow_mode(s_status_layer, GTextOverflowModeWordWrap);
  text_layer_set_font(s_status_layer,
                      fonts_get_system_font(FONT_KEY_GOTHIC_18));
  layer_add_child(root, text_layer_get_layer(s_status_layer));

  // Menu (hidden while loading)
  s_menu_layer = menu_layer_create(bounds);
  menu_layer_set_callbacks(s_menu_layer, NULL, (MenuLayerCallbacks){
    .get_num_rows   = prv_get_num_rows,
    .draw_row       = prv_draw_row,
    .get_cell_height = prv_get_cell_height,
    .select_click   = prv_select_click,
  });
  menu_layer_set_click_config_onto_window(s_menu_layer, window);
  layer_set_hidden(menu_layer_get_layer(s_menu_layer), true);
  layer_add_child(root, menu_layer_get_layer(s_menu_layer));

  // Start fetching
  s_target_count = 0;
  s_loading = true;
  lifx_fetch_lights();
}

static void prv_window_unload(Window *window) {
  menu_layer_destroy(s_menu_layer);
  text_layer_destroy(s_status_layer);
  window_destroy(s_window);
  s_window = NULL;
}

// ── Public API ────────────────────────────────────────────────────────────────

void target_picker_push(AppState *state) {
  s_state = state;
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load   = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);
}

void target_picker_add_target(int index, const char *name, const char *selector) {
  if (!s_window || index < 0 || index >= MAX_TARGETS) return;

  strncpy(s_targets[index].name,     name,     TARGET_NAME_LEN - 1);
  strncpy(s_targets[index].selector, selector, TARGET_SELECTOR_LEN - 1);
  s_targets[index].name[TARGET_NAME_LEN - 1]         = '\0';
  s_targets[index].selector[TARGET_SELECTOR_LEN - 1] = '\0';

  if (index + 1 > s_target_count) s_target_count = index + 1;
}

void target_picker_pop(void) {
  if (s_window) window_stack_remove(s_window, true);
}

void target_picker_targets_done(int count) {
  if (!s_window) return;
  s_loading = false;

  if (count == 0) {
    text_layer_set_text(s_status_layer,
                        "No lights found.\nCheck API token in Pebble settings.");
    // Keep status visible, keep menu hidden
  } else {
    layer_set_hidden(text_layer_get_layer(s_status_layer), true);
    layer_set_hidden(menu_layer_get_layer(s_menu_layer), false);
    menu_layer_reload_data(s_menu_layer);
  }
}
