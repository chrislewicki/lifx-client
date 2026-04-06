#include "main_window.h"
#include "target_picker.h"
#include "color_window.h"
#include "help_window.h"
#include "../services/lifx_service.h"

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

// ── Warmth presets ─────────────────────────────────────────────────────────────

typedef struct { const char *name; int kelvin; } WarmthPreset;

static const WarmthPreset WARMTH_PRESETS[] = {
  { "Daylight",   6500 },  // index 0 — lowest warmth
  { "Cool White", 5000 },
  { "Neutral",    4000 },
  { "Soft White", 3500 },  // index 3 — default
  { "Warm White", 3000 },
  { "Candle",     2500 },  // index 5 — highest warmth
};
#define NUM_WARMTH_PRESETS 6

#if defined(PBL_COLOR)
// Approximate display colors for each warmth preset (Daylight → Candle)
static const GColor WARMTH_COLORS[NUM_WARMTH_PRESETS] = {
  GColorCyan,          // Daylight   6500K
  GColorWhite,         // Cool White 5000K
  GColorYellow,        // Neutral    4000K
  GColorChromeYellow,  // Soft White 3500K
  GColorRajah,         // Warm White 3000K
  GColorOrange,        // Candle     2500K
};
// Matches COLOR_PRESETS order in color_window.c
static const GColor COLOR_SWATCHES[] = {
  GColorRed, GColorOrange, GColorYellow, GColorIslamicGreen,
  GColorCyan, GColorBlue, GColorVividViolet, GColorFashionMagenta,
};
#endif

// ── Layout constants ───────────────────────────────────────────────────────────

#define HEADER_H        22
#define GAP              2
#define FOOTER_H        18
#define DEBOUNCE_MS    350
#define BRIGHTNESS_STEP  5

// ── State ──────────────────────────────────────────────────────────────────────

typedef enum { ACTIVE_BRIGHTNESS, ACTIVE_WARMTH } ActiveControl;

static Window        *s_window;
static AppState      *s_state;
static ActiveControl  s_active = ACTIVE_BRIGHTNESS;
static AppTimer      *s_debounce_timer = NULL;

#if defined(PBL_ROUND)
static Layer *s_round_layer;
#else
static Layer     *s_brightness_layer;
static Layer     *s_warmth_layer;
static TextLayer *s_target_layer;
static TextLayer *s_footer_layer;
#endif

// ── Actions window ─────────────────────────────────────────────────────────────

static Window          *s_actions_window;
static SimpleMenuLayer *s_actions_menu;
static SimpleMenuSection s_actions_section;
static SimpleMenuItem    s_actions_items[3];

static void prv_action_selected(int index, void *context) {
  window_stack_remove(s_actions_window, true);
  if (index == 0) {
    target_picker_push(s_state);
  } else if (index == 1) {
    color_window_push(s_state);
  } else {
    help_window_push();
  }
}

static void prv_actions_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  s_actions_items[0] = (SimpleMenuItem){ .title = "Select Target", .callback = prv_action_selected };
  s_actions_items[1] = (SimpleMenuItem){ .title = "Color Mode",    .callback = prv_action_selected };
  s_actions_items[2] = (SimpleMenuItem){ .title = "How to Use",    .callback = prv_action_selected };
  s_actions_section  = (SimpleMenuSection){ .items = s_actions_items, .num_items = 3 };
  s_actions_menu = simple_menu_layer_create(bounds, window, &s_actions_section, 1, NULL);
  layer_add_child(root, simple_menu_layer_get_layer(s_actions_menu));
}

static void prv_actions_window_unload(Window *window) {
  simple_menu_layer_destroy(s_actions_menu);
  window_destroy(s_actions_window);
  s_actions_window = NULL;
}

static void prv_open_actions(void) {
  s_actions_window = window_create();
  window_set_window_handlers(s_actions_window, (WindowHandlers){
    .load   = prv_actions_window_load,
    .unload = prv_actions_window_unload,
  });
  window_stack_push(s_actions_window, true);
}

// ── Round display: arc-based UI ────────────────────────────────────────────────

#if defined(PBL_ROUND)

// Arc spans 270°, gap sits at the bottom (6 o'clock).
// Angles: start=225° (7:30), sweep clockwise 270° to 135° (1:30).
#define ARC_OUTER_INSET   4
#define ARC_OUTER_THICK  18
#define ARC_RING_GAP      3
#define ARC_INNER_THICK  13
#define ARC_INNER_INSET  (ARC_OUTER_INSET + ARC_OUTER_THICK + ARC_RING_GAP)
#define ARC_START_DEG   225
#define ARC_SWEEP_DEG   270

static void prv_draw_ring(GContext *ctx, GRect rect, int thickness,
                          GColor track_col, GColor fill_col, int fill_pct) {
  int32_t start = DEG_TO_TRIGANGLE(ARC_START_DEG);
  int32_t end   = DEG_TO_TRIGANGLE(ARC_START_DEG + ARC_SWEEP_DEG);

  graphics_context_set_fill_color(ctx, track_col);
  graphics_fill_radial(ctx, rect, GOvalScaleModeFitCircle, thickness, start, end);

  if (fill_pct > 0) {
    int32_t fill_end = start + (int32_t)((int64_t)(end - start) * fill_pct / 100);
    graphics_context_set_fill_color(ctx, fill_col);
    graphics_fill_radial(ctx, rect, GOvalScaleModeFitCircle, thickness, start, fill_end);
  }
}

static void prv_round_update(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);

  int bright_pct = s_state->brightness;
  int warmth_pct = s_state->in_color_mode
    ? (s_state->color_index * 100 / 7)   // 7 = NUM_COLOR_PRESETS - 1
    : (s_state->warmth_index * 100 / (NUM_WARMTH_PRESETS - 1));

  bool b_active = (s_active == ACTIVE_BRIGHTNESS);

#if defined(PBL_COLOR)
  GColor track      = GColorOxfordBlue;
  GColor b_on       = GColorVividCerulean;
  GColor b_off      = GColorCadetBlue;
  GColor w_on       = s_state->in_color_mode
                        ? COLOR_SWATCHES[s_state->color_index]
                        : WARMTH_COLORS[s_state->warmth_index];
  GColor w_off      = GColorDarkGray;
  GColor text_col   = GColorWhite;
#else
  GColor track      = GColorDarkGray;
  GColor b_on       = GColorWhite;
  GColor b_off      = GColorLightGray;
  GColor w_on       = GColorWhite;
  GColor w_off      = GColorLightGray;
  GColor text_col   = GColorWhite;
#endif

  // Outer arc = Brightness
  prv_draw_ring(ctx, grect_inset(bounds, GEdgeInsets(ARC_OUTER_INSET)), ARC_OUTER_THICK,
                track, b_active ? b_on : b_off, bright_pct);

  // Inner arc = Warmth / Color
  prv_draw_ring(ctx, grect_inset(bounds, GEdgeInsets(ARC_INNER_INSET)), ARC_INNER_THICK,
                track, !b_active ? w_on : w_off, warmth_pct);

  // Center text — use inner inset as horizontal padding so text clears the ring tracks
  int  text_x = ARC_INNER_INSET;
  int  text_w = bounds.size.w - text_x * 2;

  GFont large_font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  GFont small_font = fonts_get_system_font(FONT_KEY_GOTHIC_14);

  int lh_l = 22, lh_s = 16, gap = 2;
  int block_h = lh_s + gap + lh_l + gap + lh_s;
  int y0 = (bounds.size.h - block_h) / 2;

  // Hint text in the arc gap (bottom, dim)
  graphics_context_set_text_color(ctx, GColorLightGray);
  graphics_draw_text(ctx, "Hold Sel: more",
    fonts_get_system_font(FONT_KEY_GOTHIC_14),
    GRect(0, bounds.size.h - 22, bounds.size.w, 14),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);

  graphics_context_set_text_color(ctx, text_col);

  // Line 1: target name
  graphics_draw_text(ctx, s_state->target_name, small_font,
    GRect(text_x, y0, text_w, lh_s),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);

  // Line 2: active control value (large)
  char val[32];
  if (b_active) {
    snprintf(val, sizeof(val), "%d%%", s_state->brightness);
  } else if (s_state->in_color_mode) {
    strncpy(val, s_state->color_name, sizeof(val) - 1);
    val[sizeof(val) - 1] = '\0';
  } else {
    strncpy(val, WARMTH_PRESETS[s_state->warmth_index].name, sizeof(val) - 1);
    val[sizeof(val) - 1] = '\0';
  }
  graphics_draw_text(ctx, val, large_font,
    GRect(text_x, y0 + lh_s + gap, text_w, lh_l),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);

  // Line 3: inactive control value (small)
  char other[32];
  if (b_active) {
    if (s_state->in_color_mode) {
      strncpy(other, s_state->color_name, sizeof(other) - 1);
    } else {
      strncpy(other, WARMTH_PRESETS[s_state->warmth_index].name, sizeof(other) - 1);
    }
    other[sizeof(other) - 1] = '\0';
  } else {
    snprintf(other, sizeof(other), "%d%%", s_state->brightness);
  }
  graphics_draw_text(ctx, other, small_font,
    GRect(text_x, y0 + lh_s + gap + lh_l + gap, text_w, lh_s),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

#endif  // PBL_ROUND

// ── Rect display: scaled slider sections ───────────────────────────────────────

#if !defined(PBL_ROUND)

static void prv_draw_section(GContext *ctx, GRect bounds, bool active,
                              const char *label, const char *value_text,
                              int fill_pct, GColor bar_color) {
  bool lg  = (bounds.size.h >= 75);   // "large" mode for Emery (200×228)
  int  pad = lg ? 8 : 5;

  GRect inner = GRect(bounds.origin.x + pad, bounds.origin.y + pad,
                      bounds.size.w - pad * 2, bounds.size.h - pad * 2);

#if defined(PBL_COLOR)
  GColor bg       = active ? GColorOxfordBlue : GColorDarkGray;
  GColor text_col = GColorWhite;
  GColor bar_bg   = GColorLightGray;
  GColor bar_fill = bar_color;
#else
  GColor bg       = active ? GColorBlack : GColorDarkGray;
  GColor text_col = GColorWhite;
  GColor bar_bg   = GColorClear;
  GColor bar_fill = GColorWhite;
#endif

  graphics_context_set_fill_color(ctx, bg);
  graphics_fill_rect(ctx, bounds, active ? 6 : 0, active ? GCornersAll : GCornerNone);

  // Label
  GFont label_font = fonts_get_system_font(lg ? FONT_KEY_GOTHIC_18 : FONT_KEY_GOTHIC_14);
  int   label_h    = lg ? 22 : 16;
  graphics_context_set_text_color(ctx, text_col);
  graphics_draw_text(ctx, label, label_font,
    GRect(inner.origin.x, inner.origin.y, inner.size.w, label_h),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  // Bar track
  int   bar_h    = lg ? 20 : 14;
  int   bar_y    = inner.origin.y + label_h + 2;
  GRect bar_rect = GRect(inner.origin.x, bar_y, inner.size.w, bar_h);

  if (!gcolor_equal(bar_bg, GColorClear)) {
    graphics_context_set_fill_color(ctx, bar_bg);
    graphics_fill_rect(ctx, bar_rect, 3, GCornersAll);
  }

  int fill_w = (inner.size.w * fill_pct) / 100;
  if (fill_w > 0) {
    graphics_context_set_fill_color(ctx, bar_fill);
    graphics_fill_rect(ctx,
      GRect(bar_rect.origin.x, bar_rect.origin.y, fill_w, bar_h), 3, GCornersAll);
  }

#if !defined(PBL_COLOR)
  graphics_context_set_stroke_color(ctx, text_col);
  graphics_draw_round_rect(ctx, bar_rect, 3);
#endif

  // Value
  GFont val_font = fonts_get_system_font(lg ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD);
  int   val_y    = bar_y + bar_h + 3;
  graphics_context_set_text_color(ctx, text_col);
  graphics_draw_text(ctx, value_text, val_font,
    GRect(inner.origin.x, val_y, inner.size.w, inner.origin.y + inner.size.h - val_y),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

static void prv_brightness_update(Layer *layer, GContext *ctx) {
  char buf[8];
  snprintf(buf, sizeof(buf), "%d%%", s_state->brightness);
  prv_draw_section(ctx, layer_get_bounds(layer),
                   s_active == ACTIVE_BRIGHTNESS, "Brightness", buf,
                   s_state->brightness, GColorVividCerulean);
}

static void prv_warmth_update(Layer *layer, GContext *ctx) {
  if (s_state->in_color_mode) {
#if defined(PBL_COLOR)
    GColor swatch = COLOR_SWATCHES[s_state->color_index];
#else
    GColor swatch = GColorBlack;
#endif
    prv_draw_section(ctx, layer_get_bounds(layer),
                     s_active == ACTIVE_WARMTH, "Color", s_state->color_name,
                     s_state->color_index * 100 / 7, swatch);
  } else {
    const WarmthPreset *p = &WARMTH_PRESETS[s_state->warmth_index];
#if defined(PBL_COLOR)
    GColor wcolor = WARMTH_COLORS[s_state->warmth_index];
#else
    GColor wcolor = GColorBlack;
#endif
    prv_draw_section(ctx, layer_get_bounds(layer),
                     s_active == ACTIVE_WARMTH, "Warmth", p->name,
                     s_state->warmth_index * 100 / (NUM_WARMTH_PRESETS - 1), wcolor);
  }
}

#endif  // !PBL_ROUND

// ── Debounced API call ─────────────────────────────────────────────────────────

static void prv_send_update(void *context) {
  s_debounce_timer = NULL;
  if (s_state->in_color_mode) {
    lifx_set_color(s_state->target_selector,
                   s_state->color_hue, s_state->color_saturation, s_state->brightness);
  } else {
    lifx_set_white(s_state->target_selector,
                   s_state->brightness, WARMTH_PRESETS[s_state->warmth_index].kelvin);
  }
}

static void prv_schedule_update(void) {
  if (s_debounce_timer) app_timer_cancel(s_debounce_timer);
  s_debounce_timer = app_timer_register(DEBOUNCE_MS, prv_send_update, NULL);
}

// ── Shared dirty-marking helper ────────────────────────────────────────────────

static void prv_mark_dirty(void) {
#if defined(PBL_ROUND)
  layer_mark_dirty(s_round_layer);
#else
  layer_mark_dirty(s_brightness_layer);
  layer_mark_dirty(s_warmth_layer);
#endif
}

// ── Click handlers ─────────────────────────────────────────────────────────────

static void prv_up_click(ClickRecognizerRef recognizer, void *context) {
  if (s_active == ACTIVE_BRIGHTNESS) {
    s_state->brightness = MIN(100, s_state->brightness + BRIGHTNESS_STEP);
  } else {
    s_state->in_color_mode = false;
    s_state->warmth_index  = MIN(NUM_WARMTH_PRESETS - 1, s_state->warmth_index + 1);
  }
  prv_mark_dirty();
  prv_schedule_update();
}

static void prv_down_click(ClickRecognizerRef recognizer, void *context) {
  if (s_active == ACTIVE_BRIGHTNESS) {
    s_state->brightness = MAX(0, s_state->brightness - BRIGHTNESS_STEP);
  } else {
    s_state->in_color_mode = false;
    s_state->warmth_index  = MAX(0, s_state->warmth_index - 1);
  }
  prv_mark_dirty();
  prv_schedule_update();
}

static void prv_select_click(ClickRecognizerRef recognizer, void *context) {
  s_active = (s_active == ACTIVE_BRIGHTNESS) ? ACTIVE_WARMTH : ACTIVE_BRIGHTNESS;
  prv_mark_dirty();
}

static void prv_select_long_click(ClickRecognizerRef recognizer, void *context) {
  prv_open_actions();
}

static void prv_click_config_provider(void *context) {
  window_single_repeating_click_subscribe(BUTTON_ID_UP,   100, prv_up_click);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN, 100, prv_down_click);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_click);
  window_long_click_subscribe(BUTTON_ID_SELECT, 700, prv_select_long_click, NULL);
}

// ── Window lifecycle ───────────────────────────────────────────────────────────

static void prv_window_appear(Window *window) {
#if defined(PBL_ROUND)
  layer_mark_dirty(s_round_layer);
#else
  text_layer_set_text(s_target_layer, s_state->target_name);
  layer_mark_dirty(s_brightness_layer);
  layer_mark_dirty(s_warmth_layer);
#endif
}

static void prv_window_load(Window *window) {
  Layer *root   = window_get_root_layer(window);
  GRect  bounds = layer_get_bounds(root);

#if defined(PBL_ROUND)

  window_set_background_color(window, GColorBlack);
  s_round_layer = layer_create(bounds);
  layer_set_update_proc(s_round_layer, prv_round_update);
  layer_add_child(root, s_round_layer);

#else

  window_set_background_color(window, GColorBlack);

  int w         = bounds.size.w - 4;   // 2px padding each side
  int section_h = (bounds.size.h - HEADER_H - GAP * 3 - FOOTER_H) / 2;

  s_target_layer = text_layer_create(GRect(2, 3, w, HEADER_H));
  text_layer_set_text(s_target_layer, s_state->target_name);
  text_layer_set_font(s_target_layer, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD));
  text_layer_set_text_alignment(s_target_layer, GTextAlignmentCenter);
  text_layer_set_overflow_mode(s_target_layer, GTextOverflowModeTrailingEllipsis);
  text_layer_set_text_color(s_target_layer, GColorWhite);
  text_layer_set_background_color(s_target_layer, GColorClear);
  layer_add_child(root, text_layer_get_layer(s_target_layer));

  s_brightness_layer = layer_create(GRect(2, HEADER_H + GAP, w, section_h));
  layer_set_update_proc(s_brightness_layer, prv_brightness_update);
  layer_add_child(root, s_brightness_layer);

  s_warmth_layer = layer_create(GRect(2, HEADER_H + GAP + section_h + GAP, w, section_h));
  layer_set_update_proc(s_warmth_layer, prv_warmth_update);
  layer_add_child(root, s_warmth_layer);

  s_footer_layer = text_layer_create(GRect(2, bounds.size.h - FOOTER_H, w, FOOTER_H));
  text_layer_set_text(s_footer_layer, "Sel: switch  Hold Sel: more");
  text_layer_set_font(s_footer_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text_alignment(s_footer_layer, GTextAlignmentCenter);
  text_layer_set_text_color(s_footer_layer, GColorLightGray);
  text_layer_set_background_color(s_footer_layer, GColorClear);
  layer_add_child(root, text_layer_get_layer(s_footer_layer));

#endif

  window_set_click_config_provider(window, prv_click_config_provider);
}

static void prv_window_unload(Window *window) {
#if defined(PBL_ROUND)
  layer_destroy(s_round_layer);
#else
  layer_destroy(s_brightness_layer);
  layer_destroy(s_warmth_layer);
  text_layer_destroy(s_target_layer);
  text_layer_destroy(s_footer_layer);
#endif
  if (s_debounce_timer) {
    app_timer_cancel(s_debounce_timer);
    s_debounce_timer = NULL;
  }
  window_destroy(s_window);
  s_window = NULL;
}

// ── Public API ─────────────────────────────────────────────────────────────────

void main_window_push(AppState *state) {
  s_state = state;
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load   = prv_window_load,
    .appear = prv_window_appear,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);
}
