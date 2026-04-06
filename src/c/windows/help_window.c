#include "help_window.h"

static const char *HELP_TEXT =
  "Controls\n\n"
  "UP / DOWN\n"
  "Adjust the active slider.\n\n"
  "SELECT\n"
  "Switch between Brightness and Warmth.\n\n"
  "HOLD SELECT\n"
  "Open the action menu (Select Target, Color Mode, How to Use).\n\n"
  "Color Mode\n\n"
  "Pick a color from the Color Mode menu. The Warmth slider will show your chosen color. "
  "Press UP or DOWN on Warmth to switch back to white light.";

static Window      *s_window = NULL;
static ScrollLayer *s_scroll;
static TextLayer   *s_text;

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  int h_pad   = PBL_IF_ROUND_ELSE(24, 4);
  int top_pad = PBL_IF_ROUND_ELSE(60, 4);
  int bot_pad = PBL_IF_ROUND_ELSE(60, 8);
  int text_w  = bounds.size.w - h_pad * 2;

  GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_14);
  GSize text_size = graphics_text_layout_get_content_size(
    HELP_TEXT, font,
    GRect(0, 0, text_w, 2000),
    GTextOverflowModeWordWrap, GTextAlignmentLeft);

  int content_h = top_pad + text_size.h + bot_pad;

  s_scroll = scroll_layer_create(bounds);
  scroll_layer_set_content_size(s_scroll, GSize(bounds.size.w, content_h));
  scroll_layer_set_click_config_onto_window(s_scroll, window);

  s_text = text_layer_create(GRect(h_pad, top_pad, text_w, text_size.h + 4));
  text_layer_set_text(s_text, HELP_TEXT);
  text_layer_set_font(s_text, font);
  text_layer_set_overflow_mode(s_text, GTextOverflowModeWordWrap);

  scroll_layer_add_child(s_scroll, text_layer_get_layer(s_text));
  layer_add_child(root, scroll_layer_get_layer(s_scroll));
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(s_text);
  scroll_layer_destroy(s_scroll);
  window_destroy(s_window);
  s_window = NULL;
}

void help_window_push(void) {
  if (s_window) return;  // already open
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load   = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);
}
