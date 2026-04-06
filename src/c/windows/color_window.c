#include "color_window.h"
#include "../services/lifx_service.h"

// ── Color presets ─────────────────────────────────────────────────────────────

typedef struct {
  const char *name;
  int hue;           // 0-360
  int saturation;    // 0-100
#if defined(PBL_COLOR)
  GColor swatch;
#endif
} ColorPreset;

static const ColorPreset COLOR_PRESETS[] = {
#if defined(PBL_COLOR)
  { "Red",    0,   100, GColorRed           },
  { "Orange", 30,  100, GColorOrange        },
  { "Yellow", 60,  100, GColorYellow        },
  { "Green",  120, 100, GColorIslamicGreen  },
  { "Cyan",   180, 100, GColorCyan          },
  { "Blue",   240, 100, GColorBlue          },
  { "Purple", 270, 100, GColorVividViolet   },
  { "Pink",   320, 100, GColorFashionMagenta},
#else
  { "Red",    0,   100 },
  { "Orange", 30,  100 },
  { "Yellow", 60,  100 },
  { "Green",  120, 100 },
  { "Cyan",   180, 100 },
  { "Blue",   240, 100 },
  { "Purple", 270, 100 },
  { "Pink",   320, 100 },
#endif
};
#define NUM_COLOR_PRESETS 8

// ── State ─────────────────────────────────────────────────────────────────────

static Window    *s_window = NULL;
static MenuLayer *s_menu_layer;
static AppState  *s_state;

// ── MenuLayer callbacks ───────────────────────────────────────────────────────

static uint16_t prv_get_num_rows(MenuLayer *layer, uint16_t section_index,
                                 void *context) {
  return NUM_COLOR_PRESETS;
}

static void prv_draw_row(GContext *ctx, const Layer *cell_layer,
                         MenuIndex *cell_index, void *context) {
  const ColorPreset *p = &COLOR_PRESETS[cell_index->row];

#if defined(PBL_COLOR)
  // Draw a 12×12 color swatch on the right side of the cell
  GRect cell_bounds = layer_get_bounds((Layer *)cell_layer);
  int swatch_size = 12;
  int swatch_x = cell_bounds.size.w - swatch_size - 6;
  int swatch_y = (cell_bounds.size.h - swatch_size) / 2;
  GRect swatch_rect = GRect(swatch_x, swatch_y, swatch_size, swatch_size);
  graphics_context_set_fill_color(ctx, p->swatch);
  graphics_fill_rect(ctx, swatch_rect, 2, GCornersAll);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_draw_round_rect(ctx, swatch_rect, 2);
#endif

  menu_cell_basic_draw(ctx, cell_layer, p->name, NULL, NULL);
}

static int16_t prv_get_cell_height(MenuLayer *layer, MenuIndex *cell_index,
                                   void *context) {
  return 36;
}

static void prv_select_click(MenuLayer *layer, MenuIndex *cell_index,
                             void *context) {
  const ColorPreset *p = &COLOR_PRESETS[cell_index->row];
  s_state->color_index     = (int)cell_index->row;
  s_state->in_color_mode   = true;
  s_state->color_hue       = p->hue;
  s_state->color_saturation= p->saturation;
  strncpy(s_state->color_name, p->name, sizeof(s_state->color_name) - 1);
  s_state->color_name[sizeof(s_state->color_name) - 1] = '\0';

  lifx_set_color(s_state->target_selector,
                 p->hue, p->saturation, s_state->brightness);

  window_stack_pop(true);
}

// ── Window lifecycle ──────────────────────────────────────────────────────────

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  s_menu_layer = menu_layer_create(bounds);
  menu_layer_set_callbacks(s_menu_layer, NULL, (MenuLayerCallbacks){
    .get_num_rows    = prv_get_num_rows,
    .draw_row        = prv_draw_row,
    .get_cell_height = prv_get_cell_height,
    .select_click    = prv_select_click,
  });
  menu_layer_set_click_config_onto_window(s_menu_layer, window);

  // Scroll to last used color
  MenuIndex idx = { .section = 0, .row = (uint16_t)s_state->color_index };
  menu_layer_set_selected_index(s_menu_layer, idx, MenuRowAlignCenter, false);

  layer_add_child(root, menu_layer_get_layer(s_menu_layer));
}

static void prv_window_unload(Window *window) {
  menu_layer_destroy(s_menu_layer);
  window_destroy(s_window);
  s_window = NULL;
}

// ── Public API ────────────────────────────────────────────────────────────────

void color_window_push(AppState *state) {
  s_state = state;
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load   = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);
}
