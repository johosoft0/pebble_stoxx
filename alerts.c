#include "pebblestocks.h"

static const uint32_t s_vibe_custom[] = { 200, 100, 200, 100, 400 };
static const VibePattern s_vibe_pattern = {
  .durations = s_vibe_custom, .num_segments = ARRAY_LENGTH(s_vibe_custom)
};

static Window    *s_alert_window;
static TextLayer *s_alert_sym;
static TextLayer *s_alert_msg;
static TextLayer *s_alert_hint;

static char s_sym_buf[SYMBOL_NAME_LEN + 4];
static char s_msg_buf[ALERT_MSG_LEN];

static void alert_load(Window *w) {
  Layer *root = window_get_root_layer(w);
  GRect b = layer_get_bounds(root);

  s_alert_sym = text_layer_create(GRect(0, 15, b.size.w, 40));
  text_layer_set_font(s_alert_sym, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD));
  text_layer_set_text_alignment(s_alert_sym, GTextAlignmentCenter);
  text_layer_set_text(s_alert_sym, s_sym_buf);
#ifdef PBL_COLOR
  text_layer_set_background_color(s_alert_sym, GColorClear);
  text_layer_set_text_color(s_alert_sym, GColorWhite);
#endif
  layer_add_child(root, text_layer_get_layer(s_alert_sym));

  s_alert_msg = text_layer_create(GRect(10, 60, b.size.w - 20, 60));
  text_layer_set_font(s_alert_msg, fonts_get_system_font(FONT_KEY_GOTHIC_24));
  text_layer_set_text_alignment(s_alert_msg, GTextAlignmentCenter);
  text_layer_set_text(s_alert_msg, s_msg_buf);
#ifdef PBL_COLOR
  text_layer_set_background_color(s_alert_msg, GColorClear);
  text_layer_set_text_color(s_alert_msg, GColorWhite);
#endif
  layer_add_child(root, text_layer_get_layer(s_alert_msg));

  s_alert_hint = text_layer_create(GRect(0, b.size.h - 28, b.size.w, 22));
  text_layer_set_font(s_alert_hint, fonts_get_system_font(FONT_KEY_GOTHIC_18));
  text_layer_set_text_alignment(s_alert_hint, GTextAlignmentCenter);
  text_layer_set_text(s_alert_hint, "SELECT to dismiss");
#ifdef PBL_COLOR
  text_layer_set_background_color(s_alert_hint, GColorClear);
  text_layer_set_text_color(s_alert_hint, GColorMelon);
#endif
  layer_add_child(root, text_layer_get_layer(s_alert_hint));
}

static void alert_unload(Window *w) {
  text_layer_destroy(s_alert_sym);
  text_layer_destroy(s_alert_msg);
  text_layer_destroy(s_alert_hint);
}

static void alert_select(ClickRecognizerRef r, void *ctx) {
  messaging_send_command(CMD_REQUEST_ACK_ALERT, 0);
  window_stack_pop(true);
}

static void alert_click_config(void *ctx) {
  window_single_click_subscribe(BUTTON_ID_SELECT, alert_select);
}

void alerts_fire_vibe(void) {
  switch (g_state.vibe_pattern) {
    case VIBE_SHORT:  vibes_short_pulse(); break;
    case VIBE_LONG:   vibes_long_pulse(); break;
    case VIBE_DOUBLE: vibes_double_pulse(); break;
    case VIBE_CUSTOM: vibes_enqueue_custom_pattern(s_vibe_pattern); break;
    default: vibes_double_pulse(); break;
  }
}

void alerts_handle_triggered(const char *symbol, const char *message) {
  alerts_fire_vibe();

  snprintf(s_sym_buf, sizeof(s_sym_buf), "!! %s !!", symbol);
  strncpy(s_msg_buf, message, ALERT_MSG_LEN - 1);
  s_msg_buf[ALERT_MSG_LEN - 1] = '\0';

  if (s_alert_window) window_destroy(s_alert_window);
  s_alert_window = window_create();
  window_set_window_handlers(s_alert_window, (WindowHandlers){
    .load = alert_load, .unload = alert_unload });
  window_set_click_config_provider(s_alert_window, alert_click_config);
#ifdef PBL_COLOR
  window_set_background_color(s_alert_window, GColorDarkCandyAppleRed);
#endif
  window_stack_push(s_alert_window, true);
}
