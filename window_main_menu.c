#include "pebblestocks.h"

static Window    *s_window;
static MenuLayer *s_menu_layer;
static TextLayer *s_topbar;

enum MainMenuItem { MENU_WATCHLIST=0, MENU_ALERTS, MENU_NEWS, MENU_ITEM_COUNT };
static char s_subtitle_buf[48];

static uint16_t menu_get_num_rows(MenuLayer *l, uint16_t s, void *d) {
  return MENU_ITEM_COUNT;
}

static int16_t menu_get_cell_height(MenuLayer *l, MenuIndex *i, void *d) {
  return 48;
}

// =============================================
// Draw small icons using graphics primitives
// =============================================

// Watchlist icon: mini bar chart (3 bars, green)
static void draw_icon_watchlist(GContext *ctx, GRect area, bool sel) {
#ifdef PBL_COLOR
  GColor c = sel ? GColorDarkGreen : GColorGreen;
  graphics_context_set_fill_color(ctx, c);
  // Three bars of increasing height
  int bx = area.origin.x, by = area.origin.y;
  int bw = 5, gap = 2;
  graphics_fill_rect(ctx, GRect(bx, by + 14, bw, 8), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(bx + bw + gap, by + 8, bw, 14), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(bx + 2*(bw+gap), by + 4, bw, 18), 0, GCornerNone);
#endif
}

// Alerts icon: bell shape (triangle + circle top)
static void draw_icon_alerts(GContext *ctx, GRect area, bool sel) {
#ifdef PBL_COLOR
  int triggered = 0;
  for (int i = 0; i < g_state.count; i++)
    if (g_state.stocks[i].alert_triggered) triggered++;
  GColor c = triggered > 0 ? (sel ? GColorDarkCandyAppleRed : GColorRed)
                            : (sel ? GColorOrange : GColorOrange);
  graphics_context_set_fill_color(ctx, c);
  int cx = area.origin.x + 10, cy = area.origin.y;
  // Bell body (triangle-ish: wider rectangle at bottom, narrow at top)
  graphics_fill_rect(ctx, GRect(cx - 2, cy + 4, 4, 3), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(cx - 4, cy + 7, 8, 3), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(cx - 6, cy + 10, 12, 4), 0, GCornerNone);
  // Bell rim
  graphics_fill_rect(ctx, GRect(cx - 8, cy + 14, 16, 2), 0, GCornerNone);
  // Clapper dot
  graphics_fill_circle(ctx, GPoint(cx, cy + 18), 2);
  // Top knob
  graphics_fill_circle(ctx, GPoint(cx, cy + 3), 2);
#endif
}

// News icon: document with lines
static void draw_icon_news(GContext *ctx, GRect area, bool sel) {
#ifdef PBL_COLOR
  GColor c = sel ? GColorBlueMoon : GColorVividCerulean;
  graphics_context_set_fill_color(ctx, c);
  int x = area.origin.x, y = area.origin.y;
  // Paper outline
  graphics_fill_rect(ctx, GRect(x, y + 2, 18, 20), 2, GCornersAll);
  // White lines on paper
  graphics_context_set_fill_color(ctx, sel ? GColorWhite : GColorBlack);
  graphics_fill_rect(ctx, GRect(x + 3, y + 6, 12, 2), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(x + 3, y + 10, 12, 2), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(x + 3, y + 14, 8, 2), 0, GCornerNone);
#endif
}

static void menu_draw_row(GContext *ctx, const Layer *cell_layer,
                           MenuIndex *cell_index, void *data) {
  int row = cell_index->row;
  GRect b = layer_get_bounds(cell_layer);
  bool sel = menu_layer_get_selected_index(s_menu_layer).row == row;

  const char *title = "";
  const char *subtitle = "";
#ifdef PBL_COLOR
  GColor accent = GColorWhite;
#endif

  switch (row) {
    case MENU_WATCHLIST:
      title = "Watchlist";
      if (g_state.is_demo) {
        subtitle = "Demo mode";
      } else if (g_state.count > 0) {
        snprintf(s_subtitle_buf, sizeof(s_subtitle_buf), "%d symbols", g_state.count);
        subtitle = s_subtitle_buf;
      } else {
        subtitle = "Configure in phone app";
      }
#ifdef PBL_COLOR
      accent = GColorGreen;
#endif
      break;
    case MENU_ALERTS: {
      title = "Alerts";
      int triggered = 0, active = 0;
      for (int i = 0; i < g_state.count; i++) {
        if (g_state.stocks[i].alert_count > 0) active++;
        if (g_state.stocks[i].alert_triggered) triggered++;
      }
      if (g_state.is_demo)
        snprintf(s_subtitle_buf, sizeof(s_subtitle_buf), "Demo alerts");
      else if (triggered > 0)
        snprintf(s_subtitle_buf, sizeof(s_subtitle_buf), "%d TRIGGERED!", triggered);
      else if (active > 0)
        snprintf(s_subtitle_buf, sizeof(s_subtitle_buf), "%d active", active);
      else
        snprintf(s_subtitle_buf, sizeof(s_subtitle_buf), "Set up in phone app");
      subtitle = s_subtitle_buf;
#ifdef PBL_COLOR
      accent = triggered > 0 ? GColorRed : GColorOrange;
#endif
      break;
    }
    case MENU_NEWS:
      title = "News";
      subtitle = g_state.is_demo ? "Requires API key" : "Latest headlines";
#ifdef PBL_COLOR
      accent = GColorVividCerulean;
#endif
      break;
  }

  // Left accent bar
#ifdef PBL_COLOR
  graphics_context_set_fill_color(ctx, sel ? GColorBlack : accent);
  graphics_fill_rect(ctx, GRect(0, 4, 3, b.size.h - 8), 0, GCornerNone);
#endif

  // Title
#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, sel ? GColorBlack : GColorWhite);
#endif
  graphics_draw_text(ctx, title, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
    GRect(10, 0, b.size.w - 36, 28),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  // Subtitle
#ifdef PBL_COLOR
  GColor sub_c = sel ? GColorDarkGray : GColorLightGray;
  if (row == MENU_ALERTS) {
    int t = 0;
    for (int i = 0; i < g_state.count; i++)
      if (g_state.stocks[i].alert_triggered) t++;
    if (t > 0) sub_c = sel ? GColorDarkCandyAppleRed : GColorRed;
  }
  graphics_context_set_text_color(ctx, sub_c);
#endif
  graphics_draw_text(ctx, subtitle, fonts_get_system_font(FONT_KEY_GOTHIC_14),
    GRect(10, 26, b.size.w - 36, 18),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  // Icon on right side
  GRect icon_area = GRect(b.size.w - 28, (b.size.h - 22) / 2, 22, 22);
  switch (row) {
    case MENU_WATCHLIST: draw_icon_watchlist(ctx, icon_area, sel); break;
    case MENU_ALERTS:    draw_icon_alerts(ctx, icon_area, sel); break;
    case MENU_NEWS:      draw_icon_news(ctx, icon_area, sel); break;
  }

  // Separator
#ifdef PBL_COLOR
  graphics_context_set_stroke_color(ctx, GColorDarkGray);
  graphics_draw_line(ctx, GPoint(6, b.size.h - 1), GPoint(b.size.w - 6, b.size.h - 1));
#endif
}

static void menu_select_click(MenuLayer *l, MenuIndex *i, void *d) {
  switch (i->row) {
    case MENU_WATCHLIST:
      if (g_state.count > 0) window_watchlist_push();
      break;
    case MENU_ALERTS:
      if (g_state.count > 0) window_alerts_push();
      break;
    case MENU_NEWS:
      if (!g_state.is_demo) {
        window_news_push();
        messaging_send_command(CMD_REQUEST_NEWS, 99);
      }
      break;
  }
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  // "STOXX" topbar
  s_topbar = text_layer_create(GRect(0, 0, bounds.size.w, 18));
  text_layer_set_font(s_topbar, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD));
  text_layer_set_text_alignment(s_topbar, GTextAlignmentCenter);
#ifdef PBL_COLOR
  text_layer_set_background_color(s_topbar, GColorDarkGreen);
  text_layer_set_text_color(s_topbar, GColorWhite);
#endif
  text_layer_set_text(s_topbar, "STOXX");
  layer_add_child(root, text_layer_get_layer(s_topbar));

  // Menu below topbar
  GRect mb = GRect(0, 18, bounds.size.w, bounds.size.h - 18);
  s_menu_layer = menu_layer_create(mb);
  menu_layer_set_callbacks(s_menu_layer, NULL, (MenuLayerCallbacks){
    .get_num_rows = menu_get_num_rows, .get_cell_height = menu_get_cell_height,
    .draw_row = menu_draw_row, .select_click = menu_select_click
  });
  menu_layer_set_click_config_onto_window(s_menu_layer, window);
  layer_add_child(root, menu_layer_get_layer(s_menu_layer));

#ifdef PBL_COLOR
  menu_layer_set_normal_colors(s_menu_layer, GColorBlack, GColorWhite);
  menu_layer_set_highlight_colors(s_menu_layer, GColorWhite, GColorBlack);
#endif
}

static void window_unload(Window *window) {
  text_layer_destroy(s_topbar); s_topbar = NULL;
  menu_layer_destroy(s_menu_layer);
}

void window_main_menu_push(void) {
  s_window = window_create();
#ifdef PBL_COLOR
  window_set_background_color(s_window, GColorBlack);
#endif
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load, .unload = window_unload });
  window_stack_push(s_window, true);
}
