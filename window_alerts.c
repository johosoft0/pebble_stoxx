#include "pebblestocks.h"
#include "format_helpers.h"

// =============================================
// Alerts List + Per-Stock Alert Detail
// List: shows alert count per stock
// Detail: shows each alert with color coding
//   Above = green, Below = red, %Chg = yellow
// =============================================
static Window    *s_window;
static MenuLayer *s_menu_layer;

// Detail sub-window
static Window      *s_detail_window;
static ScrollLayer *s_detail_scroll;
static Layer       *s_detail_draw;
static int          s_detail_idx = -1;
static int          s_detail_height = 200;

// =============================================
// Alert detail — custom draw with colors
// =============================================

static int draw_line(GContext *ctx, const char *text, GFont font,
                     int y, int w, GColor color) {
#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, color);
#endif
  GRect box = GRect(6, y, w - 12, 200);
  GSize sz = graphics_text_layout_get_content_size(text, font, box,
               GTextOverflowModeWordWrap, GTextAlignmentLeft);
  graphics_draw_text(ctx, text, font, GRect(6, y, w - 12, sz.h + 2),
    GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
  return y + sz.h + 2;
}

static GColor alert_color(uint8_t type) {
  switch (type) {
    case ALERT_ABOVE:      return GColorGreen;
    case ALERT_BELOW:      return GColorRed;
    case ALERT_PCT_CHANGE: return GColorYellow;
    default:               return GColorLightGray;
  }
}

static void detail_draw_proc(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int w = b.size.w;
  int y = 4;

  if (s_detail_idx < 0 || s_detail_idx >= g_state.count) return;
  StockData *s = &g_state.stocks[s_detail_idx];

  GFont f24b = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
  GFont f18  = fonts_get_system_font(FONT_KEY_GOTHIC_18);
  GFont f18b = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  GFont f14  = fonts_get_system_font(FONT_KEY_GOTHIC_14);

  // Header: symbol + price
  char hdr[32];
  if (s->price > 0) {
    char pb[PRICE_STR_LEN];
    format_price(pb, sizeof(pb), s->price);
    snprintf(hdr, sizeof(hdr), "%s  %s", s->symbol, pb);
  } else {
    snprintf(hdr, sizeof(hdr), "%s", s->symbol);
  }
  y = draw_line(ctx, hdr, f24b, y, w, GColorWhite);
  y += 4;

  // No alerts case
  if (s->alert_count == 0) {
    // Check if this is the SETUP demo entry
    if (strcmp(s->symbol, "SETUP") == 0) {
      y = draw_line(ctx, "This is demo data.", f18, y, w, GColorLightGray);
      y += 4;
      y = draw_line(ctx, "To get started:", f18b, y, w, GColorWhite);
      y += 2;
      y = draw_line(ctx, "1. Go to finnhub.io", f14, y, w, GColorVividCerulean);
      y = draw_line(ctx, "2. Sign up (free)", f14, y, w, GColorVividCerulean);
      y = draw_line(ctx, "3. Copy your API key", f14, y, w, GColorVividCerulean);
      y = draw_line(ctx, "4. Open STOXX settings\n   on your phone", f14, y, w, GColorVividCerulean);
      y = draw_line(ctx, "5. Paste API key", f14, y, w, GColorVividCerulean);
      y = draw_line(ctx, "6. Add your stocks!", f14, y, w, GColorVividCerulean);
    } else {
      y = draw_line(ctx, "No alerts set.", f18, y, w, GColorLightGray);
      y += 4;
      y = draw_line(ctx, "Configure alerts in\nphone app settings.", f14, y, w, GColorLightGray);
    }
    s_detail_height = y + 10;
    return;
  }

  // Triggered banner
  if (s->alert_triggered && s->alert_msg[0]) {
#ifdef PBL_COLOR
    graphics_context_set_fill_color(ctx, GColorRed);
    graphics_fill_rect(ctx, GRect(0, y, w, 24), 0, GCornerNone);
#endif
    y = draw_line(ctx, s->alert_msg, f18b, y + 2, w, GColorWhite);
    y += 4;
  }

  // Alert 1 — always show
  {
    char a1[36];
    format_alert(a1, sizeof(a1), s->alert_type, s->alert_threshold);
#ifdef PBL_COLOR
    // Color dot before alert text
    GColor c1 = alert_color(s->alert_type);
    graphics_context_set_fill_color(ctx, c1);
    graphics_fill_circle(ctx, GPoint(12, y + 11), 4);
#endif
    char line[40];
    snprintf(line, sizeof(line), "     %s", a1);
    y = draw_line(ctx, line, f18b, y, w, alert_color(s->alert_type));
  }

  // Alert 2 — show if present
  if (s->alert_type2 != ALERT_NONE && s->alert_count >= 2) {
    char a2[36];
    format_alert(a2, sizeof(a2), s->alert_type2, s->alert_threshold2);
#ifdef PBL_COLOR
    GColor c2 = alert_color(s->alert_type2);
    graphics_context_set_fill_color(ctx, c2);
    graphics_fill_circle(ctx, GPoint(12, y + 11), 4);
#endif
    char line[40];
    snprintf(line, sizeof(line), "     %s", a2);
    y = draw_line(ctx, line, f18b, y, w, alert_color(s->alert_type2));
  }

  // +N more
  if (s->alert_count > 2) {
    char more[24];
    snprintf(more, sizeof(more), "+%d more in settings",
             s->alert_count - 2);
    y += 2;
    y = draw_line(ctx, more, f14, y, w, GColorDarkGray);
  }

  // Edit hint
  y += 8;
  y = draw_line(ctx, "Edit in phone app\nsettings.", f14, y, w, GColorDarkGray);

  s_detail_height = y + 10;
}

// =============================================
// Alert detail window handlers
// =============================================

static void detail_select(ClickRecognizerRef r, void *ctx) {
  if (s_detail_idx >= 0 && s_detail_idx < g_state.count &&
      g_state.stocks[s_detail_idx].alert_triggered) {
    g_state.stocks[s_detail_idx].alert_triggered = false;
    g_state.stocks[s_detail_idx].alert_msg[0] = '\0';
    messaging_send_command(CMD_REQUEST_ACK_ALERT, s_detail_idx);
    window_stack_pop(true);
  }
}

static void detail_click_config(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, detail_select);
}

static void detail_load(Window *w) {
  Layer *root = window_get_root_layer(w);
  GRect bounds = layer_get_bounds(root);

  s_detail_scroll = scroll_layer_create(bounds);
  scroll_layer_set_click_config_onto_window(s_detail_scroll, w);

  s_detail_draw = layer_create(GRect(0, 0, bounds.size.w, 500));
  layer_set_update_proc(s_detail_draw, detail_draw_proc);
  scroll_layer_add_child(s_detail_scroll, s_detail_draw);
  scroll_layer_set_content_size(s_detail_scroll, GSize(bounds.size.w, 500));
  layer_add_child(root, scroll_layer_get_layer(s_detail_scroll));
}

static void detail_unload(Window *w) {
  layer_destroy(s_detail_draw); s_detail_draw = NULL;
  scroll_layer_destroy(s_detail_scroll); s_detail_scroll = NULL;
  s_detail_window = NULL;
  // Refresh list in case triggered was cleared
  if (s_menu_layer) menu_layer_reload_data(s_menu_layer);
}

static void push_alert_detail(int idx) {
  s_detail_idx = idx;
  s_detail_window = window_create();
#ifdef PBL_COLOR
  window_set_background_color(s_detail_window, GColorBlack);
#endif
  window_set_window_handlers(s_detail_window, (WindowHandlers){
    .load = detail_load, .unload = detail_unload
  });
  window_stack_push(s_detail_window, true);
}

// =============================================
// Alerts list
// =============================================

static uint16_t menu_get_num_rows(MenuLayer *l, uint16_t s, void *d) {
  return g_state.count > 0 ? g_state.count : 1;
}

static int16_t menu_get_cell_height(MenuLayer *l, MenuIndex *i, void *d) {
  return 48;
}

static void menu_draw_row(GContext *ctx, const Layer *cell_layer,
                           MenuIndex *cell_index, void *data) {
  if (g_state.count == 0) {
    menu_cell_basic_draw(ctx, cell_layer, "No Symbols", "Add in phone app", NULL);
    return;
  }

  int idx = cell_index->row;
  if (idx >= g_state.count) return;
  StockData *s = &g_state.stocks[idx];
  GRect b = layer_get_bounds(cell_layer);
  bool sel = menu_layer_get_selected_index(s_menu_layer).row == idx;

  // Left accent bar
#ifdef PBL_COLOR
  GColor bar = s->alert_triggered ? GColorRed :
               s->alert_count > 0 ? GColorGreen : GColorDarkGray;
  graphics_context_set_fill_color(ctx, sel ? GColorBlack : bar);
  graphics_fill_rect(ctx, GRect(0, 2, 4, b.size.h - 4), 0, GCornerNone);
#endif

  // Line 1: symbol
#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, sel ? GColorBlack : GColorWhite);
#endif
  graphics_draw_text(ctx, s->symbol,
    fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
    GRect(8, 0, b.size.w - 14, 28),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  // Line 2: alert count
  char line2[32];
  if (s->alert_triggered) {
    snprintf(line2, sizeof(line2), "TRIGGERED!");
  } else if (s->alert_count > 1) {
    snprintf(line2, sizeof(line2), "%d alerts", s->alert_count);
  } else if (s->alert_count == 1) {
    snprintf(line2, sizeof(line2), "1 alert");
  } else {
    snprintf(line2, sizeof(line2), "No alerts");
  }

#ifdef PBL_COLOR
  GColor c2 = s->alert_triggered ? (sel ? GColorDarkCandyAppleRed : GColorRed) :
              s->alert_count > 0 ? (sel ? GColorDarkGreen : GColorGreen) :
              GColorDarkGray;
  graphics_context_set_text_color(ctx, c2);
#endif
  graphics_draw_text(ctx, line2,
    fonts_get_system_font(FONT_KEY_GOTHIC_18),
    GRect(8, 24, b.size.w - 14, 20),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  // Separator
#ifdef PBL_COLOR
  graphics_context_set_stroke_color(ctx, GColorDarkGray);
  graphics_draw_line(ctx, GPoint(8, b.size.h - 1), GPoint(b.size.w - 8, b.size.h - 1));
#endif
}

static void menu_select_click(MenuLayer *l, MenuIndex *i, void *d) {
  int idx = i->row;
  if (idx >= g_state.count) return;
  push_alert_detail(idx);
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  s_menu_layer = menu_layer_create(bounds);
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
}

static void window_unload(Window *window) {
  menu_layer_destroy(s_menu_layer); s_menu_layer = NULL; s_window = NULL;
}

void window_alerts_push(void) {
  s_window = window_create();
#ifdef PBL_COLOR
  window_set_background_color(s_window, GColorBlack);
#endif
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load, .unload = window_unload
  });
  window_stack_push(s_window, true);
}
