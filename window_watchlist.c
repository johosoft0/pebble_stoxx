#include "pebblestocks.h"
#include "format_helpers.h"

static Window    *s_window;
static MenuLayer *s_menu_layer;
static TextLayer *s_header_layer;
static char s_header_buf[32];

static void update_header(void) {
  if (g_state.last_update[0] != '\0') {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    snprintf(s_header_buf, sizeof(s_header_buf), "As of %d/%d @ %s",
             t->tm_mon + 1, t->tm_mday, g_state.last_update);
  } else {
    snprintf(s_header_buf, sizeof(s_header_buf), "PebbleStocks");
  }
  if (s_header_layer) text_layer_set_text(s_header_layer, s_header_buf);
}

static uint16_t menu_get_num_rows(MenuLayer *l, uint16_t s, void *d) {
  return g_state.count > 0 ? g_state.count : 1;
}

static int16_t menu_get_cell_height(MenuLayer *l, MenuIndex *i, void *d) {
  return 52;
}

static void menu_draw_row(GContext *ctx, const Layer *cell_layer,
                           MenuIndex *cell_index, void *data) {
  if (g_state.count == 0) {
    menu_cell_basic_draw(ctx, cell_layer, "No symbols",
                         "Configure in phone app", NULL);
    return;
  }

  int idx = cell_index->row;
  if (idx >= g_state.count) return;
  StockData *s = &g_state.stocks[idx];
  GRect b = layer_get_bounds(cell_layer);
  bool pos = (s->change >= 0);
  bool sel = menu_layer_get_selected_index(s_menu_layer).row == idx;

  // LINE 1: "AAPL - Apple Inc."
  char line1[42];
  if (s->company[0])
    snprintf(line1, sizeof(line1), "%s - %s", s->symbol, s->company);
  else
    snprintf(line1, sizeof(line1), "%s", s->symbol);

#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, sel ? GColorBlack : GColorWhite);
#endif
  graphics_draw_text(ctx, line1,
    fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
    GRect(6, 0, b.size.w - 12, 20),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  if (s->price > 0) {
    char price_buf[PRICE_STR_LEN];
    char pct_buf[PRICE_STR_LEN];
    format_price(price_buf, sizeof(price_buf), s->price);
    format_percent(pct_buf, sizeof(pct_buf), s->change_pct);

    // Combine into one line: "$189.45  +1.58%"
    // Use 18pt bold so even "$1,234.56  +12.34%" fits on 144px
    char line2[36];
    snprintf(line2, sizeof(line2), "%s  %s", price_buf, pct_buf);

#ifdef PBL_COLOR
    if (sel) {
      graphics_context_set_text_color(ctx, pos ? GColorDarkGreen : GColorDarkCandyAppleRed);
    } else {
      graphics_context_set_text_color(ctx, pos ? GColorGreen : GColorRed);
    }
#endif
    graphics_draw_text(ctx, line2,
      fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
      GRect(6, 18, b.size.w - 12, 28),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

    // Alert dot
    if (s->alert_count > 0) {
#ifdef PBL_COLOR
      graphics_context_set_fill_color(ctx,
        s->alert_triggered ? GColorYellow : GColorDarkGray);
      graphics_fill_circle(ctx, GPoint(b.size.w - 7, 8), 4);
      if (s->alert_triggered) {
        graphics_context_set_text_color(ctx, GColorBlack);
        graphics_draw_text(ctx, "!",
          fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),
          GRect(b.size.w - 12, -1, 10, 16),
          GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
      }
#endif
    }
  } else {
#ifdef PBL_COLOR
    graphics_context_set_text_color(ctx, GColorDarkGray);
#endif
    graphics_draw_text(ctx, "Waiting for data...",
      fonts_get_system_font(FONT_KEY_GOTHIC_18),
      GRect(6, 22, b.size.w - 12, 22),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  }

#ifdef PBL_COLOR
  graphics_context_set_stroke_color(ctx, GColorDarkGray);
  graphics_draw_line(ctx, GPoint(6, b.size.h - 1), GPoint(b.size.w - 6, b.size.h - 1));
#endif
}

static void menu_select_click(MenuLayer *l, MenuIndex *i, void *d) {
  int idx = i->row;
  if (idx >= g_state.count) return;
  messaging_send_command(CMD_REQUEST_DETAIL, idx);
  window_detail_push(idx);
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  s_header_layer = text_layer_create(GRect(0, 0, bounds.size.w, 16));
  text_layer_set_font(s_header_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text_alignment(s_header_layer, GTextAlignmentCenter);
#ifdef PBL_COLOR
  text_layer_set_background_color(s_header_layer, GColorDarkGray);
  text_layer_set_text_color(s_header_layer, GColorLightGray);
#endif
  update_header();
  layer_add_child(root, text_layer_get_layer(s_header_layer));

  GRect mb = GRect(0, 16, bounds.size.w, bounds.size.h - 16);
  s_menu_layer = menu_layer_create(mb);
  menu_layer_set_callbacks(s_menu_layer, NULL, (MenuLayerCallbacks){
    .get_num_rows    = menu_get_num_rows,
    .get_cell_height = menu_get_cell_height,
    .draw_row        = menu_draw_row,
    .select_click    = menu_select_click
  });
  menu_layer_set_click_config_onto_window(s_menu_layer, window);
  layer_add_child(root, menu_layer_get_layer(s_menu_layer));

#ifdef PBL_COLOR
  menu_layer_set_normal_colors(s_menu_layer, GColorBlack, GColorWhite);
  menu_layer_set_highlight_colors(s_menu_layer, GColorWhite, GColorBlack);
#endif

  messaging_send_command(CMD_REQUEST_REFRESH, 0);
}

static void window_unload(Window *window) {
  text_layer_destroy(s_header_layer); s_header_layer = NULL;
  menu_layer_destroy(s_menu_layer); s_menu_layer = NULL;
  s_window = NULL;
}

void window_watchlist_push(void) {
  s_window = window_create();
#ifdef PBL_COLOR
  window_set_background_color(s_window, GColorBlack);
#endif
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load, .unload = window_unload
  });
  window_stack_push(s_window, true);
}

void ui_refresh_watchlist(void) {
  if (s_menu_layer) menu_layer_reload_data(s_menu_layer);
  update_header();
}
