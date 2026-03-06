#include "pebblestocks.h"
#include "format_helpers.h"

// =============================================
// Stock Detail — redesigned for 144x168 Pebble
//
// Layout (scrollable):
// ─────────────────────
//  AAPL                  28_BOLD white
//  Apple Inc.            14 gray
//
//  $189.45               28_BOLD green/red
//  +$2.95  +1.58%        18_BOLD green/red
// ─────────────────────  separator
//  O $187.20   H $190.10 14 gray (two-col)
//  L $186.80   P $186.50 14 gray (two-col)
// ─────────────────────  separator
//  Entry   $150.00       14 cyan
//  P/L     +$39.45       14 green/red
//  Target  $220.00       14 cyan
//  To go   +$30.55       14 green/red
// ─────────────────────  separator
//  2 alerts armed        14 green
// ─────────────────────
// =============================================

static Window      *s_window;
static TextLayer   *s_topbar;
static TextLayer   *s_live_bar;
static ScrollLayer *s_scroll_layer;
static Layer       *s_content_layer;
static int          s_current_index = -1;
static bool         s_live_mode = false;
static int          s_content_height = 400;

static char s_topbar_buf[28];

static void update_topbar(void) {
  if (g_state.last_update[0] != '\0') {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    snprintf(s_topbar_buf, sizeof(s_topbar_buf), "As of %d/%d @ %s",
             t->tm_mon + 1, t->tm_mday, g_state.last_update);
  } else {
    snprintf(s_topbar_buf, sizeof(s_topbar_buf), "Loading...");
  }
  if (s_topbar) text_layer_set_text(s_topbar, s_topbar_buf);
}

// =============================================
// Drawing helpers
// =============================================

// Draw text, return new Y after text
static int dtxt(GContext *ctx, const char *text, GFont font,
                int x, int y, int w, GColor color) {
#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, color);
#endif
  GRect box = GRect(x, y, w, 200);
  GSize sz = graphics_text_layout_get_content_size(text, font, box,
               GTextOverflowModeWordWrap, GTextAlignmentLeft);
  graphics_draw_text(ctx, text, font, GRect(x, y, w, sz.h + 2),
    GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
  return y + sz.h + 2;
}

// Draw a thin separator line
static void dsep(GContext *ctx, int y, int w) {
#ifdef PBL_COLOR
  graphics_context_set_stroke_color(ctx, GColorDarkGray);
  graphics_draw_line(ctx, GPoint(4, y), GPoint(w - 4, y));
#endif
}

// Draw two items side by side: "O $187.20   H $190.10"
static int dtwo(GContext *ctx, GFont font, int y, int w,
                const char *l1, const char *v1,
                const char *l2, const char *v2, GColor color) {
  char left[20], right[20];
  snprintf(left, sizeof(left), "%s %s", l1, v1);
  snprintf(right, sizeof(right), "%s %s", l2, v2);
#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, color);
#endif
  graphics_draw_text(ctx, left, font, GRect(4, y, w/2 - 2, 18),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  graphics_draw_text(ctx, right, font, GRect(w/2 + 2, y, w/2 - 6, 18),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  return y + 17;
}

// Draw label + value on one line, label left-aligned, value right-aligned
static int dlabel(GContext *ctx, GFont font, int y, int w,
                  const char *label, const char *value,
                  GColor lc, GColor vc) {
#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, lc);
#endif
  graphics_draw_text(ctx, label, font, GRect(4, y, w/2 - 2, 18),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, vc);
#endif
  graphics_draw_text(ctx, value, font, GRect(w/2, y, w/2 - 4, 18),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentRight, NULL);
  return y + 17;
}

// =============================================
// Main content draw
// =============================================
static void content_draw(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int w = b.size.w;
  int y = 0;

  if (s_current_index < 0 || s_current_index >= g_state.count) {
    dtxt(ctx, "No data", fonts_get_system_font(FONT_KEY_GOTHIC_18), 4, 20, w - 8, GColorWhite);
    return;
  }

  StockData *s = &g_state.stocks[s_current_index];

  // Special SETUP demo page — show instructions
  if (strcmp(s->symbol, "SETUP") == 0 && s->price == 0) {
    GFont f24b = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
    GFont f18  = fonts_get_system_font(FONT_KEY_GOTHIC_18);
    GFont f14  = fonts_get_system_font(FONT_KEY_GOTHIC_14);

    y = dtxt(ctx, "Get Started", f24b, 4, y, w - 8, GColorWhite);
    y += 4;
    y = dtxt(ctx, "STOXX needs a free\nFinnhub API key to\nfetch live prices.", f18, 4, y, w - 8, GColorLightGray);
    y += 6;
    y = dtxt(ctx, "1. Visit finnhub.io\n   on your computer", f14, 4, y, w - 8, GColorVividCerulean);
    y += 2;
    y = dtxt(ctx, "2. Create a free\n   account", f14, 4, y, w - 8, GColorVividCerulean);
    y += 2;
    y = dtxt(ctx, "3. Copy your API key\n   from the dashboard", f14, 4, y, w - 8, GColorVividCerulean);
    y += 2;
    y = dtxt(ctx, "4. Open STOXX settings\n   on your phone", f14, 4, y, w - 8, GColorVividCerulean);
    y += 2;
    y = dtxt(ctx, "5. Paste your key and\n   add stock symbols", f14, 4, y, w - 8, GColorVividCerulean);
    y += 6;
    y = dtxt(ctx, "This demo data will\ndisappear once you\nconfigure your key.", f14, 4, y, w - 8, GColorDarkGray);

    s_content_height = y + 12;
    return;
  }

  GFont f28  = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
  GFont f18b = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  GFont f14  = fonts_get_system_font(FONT_KEY_GOTHIC_14);

  bool pos = (s->change >= 0);
#ifdef PBL_COLOR
  GColor pc = pos ? GColorGreen : GColorRed;
#else
  GColor pc = GColorWhite;
#endif

  // === SYMBOL ===
  y = dtxt(ctx, s->symbol, f28, 4, y, w - 8, GColorWhite);

  // === Company (tiny, gray) ===
  if (s->company[0]) {
    y = dtxt(ctx, s->company, f14, 4, y - 2, w - 8, GColorLightGray);
  }
  y += 2;

  // === PRICE (big, colored) ===
  char pb[PRICE_STR_LEN];
  format_price(pb, sizeof(pb), s->price);
  y = dtxt(ctx, pb, f28, 4, y, w - 8, pc);

  // === Change + Percent (medium bold, colored) ===
  char cb[PRICE_STR_LEN], ptb[PRICE_STR_LEN], chg[36];
  format_change(cb, sizeof(cb), s->change);
  format_percent(ptb, sizeof(ptb), s->change_pct);
  snprintf(chg, sizeof(chg), "%s  %s", cb, ptb);
  y = dtxt(ctx, chg, f18b, 4, y, w - 8, pc);

  y += 3;
  dsep(ctx, y, w);
  y += 4;

  // === OHLC (two columns, tiny, gray) ===
  char ob[PRICE_STR_LEN], hb2[PRICE_STR_LEN], lb2[PRICE_STR_LEN], pcb[PRICE_STR_LEN];
  format_price(ob, sizeof(ob), s->day_open);
  format_price(hb2, sizeof(hb2), s->day_high);
  format_price(lb2, sizeof(lb2), s->day_low);
  format_price(pcb, sizeof(pcb), s->prev_close);

  y = dtwo(ctx, f14, y, w, "O", ob, "H", hb2, GColorLightGray);
  y = dtwo(ctx, f14, y, w, "L", lb2, "P", pcb, GColorLightGray);

  // === ENTRY / TARGET (if set) ===
  if (s->entry_price > 0 || s->target_price > 0) {
    y += 2;
    dsep(ctx, y, w);
    y += 4;

    if (s->entry_price > 0) {
      char eb[PRICE_STR_LEN], gb[PRICE_STR_LEN];
      format_price(eb, sizeof(eb), s->entry_price);
      format_change(gb, sizeof(gb), s->price - s->entry_price);
      bool epos = (s->price - s->entry_price) >= 0;

      y = dlabel(ctx, f14, y, w, "Entry", eb,
                 GColorVividCerulean, GColorVividCerulean);
      y = dlabel(ctx, f14, y, w, "P/L", gb,
                 GColorLightGray, epos ? GColorGreen : GColorRed);
    }
    if (s->target_price > 0) {
      char tb[PRICE_STR_LEN], ttb[PRICE_STR_LEN];
      format_price(tb, sizeof(tb), s->target_price);
      format_change(ttb, sizeof(ttb), s->target_price - s->price);
      bool tpos = (s->target_price - s->price) >= 0;

      y = dlabel(ctx, f14, y, w, "Target", tb,
                 GColorVividCerulean, GColorVividCerulean);
      y = dlabel(ctx, f14, y, w, "To go", ttb,
                 GColorLightGray, tpos ? GColorGreen : GColorRed);
    }
  }

  // === ALERTS ===
  if (s->alert_count > 0) {
    y += 2;
    dsep(ctx, y, w);
    y += 4;

    char al[40];
    snprintf(al, sizeof(al), "%d alert%s%s",
             s->alert_count, s->alert_count > 1 ? "s" : "",
             s->alert_triggered ? " TRIGGERED!" : " armed");
    y = dtxt(ctx, al, f14, 4, y, w - 8,
             s->alert_triggered ? GColorRed : GColorGreen);
  }

  s_content_height = y + 12;
}

// =============================================
// Buttons — SELECT toggles LIVE
// =============================================
static void select_click(ClickRecognizerRef r, void *ctx) {
  s_live_mode = !s_live_mode;
  if (s_live_mode) {
    messaging_send_command(CMD_START_LIVE, s_current_index);
    text_layer_set_text(s_live_bar, " LIVE");
    layer_set_hidden(text_layer_get_layer(s_live_bar), false);
    layer_set_hidden(text_layer_get_layer(s_topbar), true);
  } else {
    messaging_send_command(CMD_STOP_LIVE, s_current_index);
    layer_set_hidden(text_layer_get_layer(s_live_bar), true);
    layer_set_hidden(text_layer_get_layer(s_topbar), false);
    update_topbar();
  }
}

static void scroll_click_config(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
}

// =============================================
// Window lifecycle
// =============================================
static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  int w = bounds.size.w, h = bounds.size.h;
  s_live_mode = false;

  // Topbar
  s_topbar = text_layer_create(GRect(0, 0, w, 16));
  text_layer_set_font(s_topbar, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text_alignment(s_topbar, GTextAlignmentCenter);
#ifdef PBL_COLOR
  text_layer_set_background_color(s_topbar, GColorDarkGray);
  text_layer_set_text_color(s_topbar, GColorLightGray);
#endif
  update_topbar();
  layer_add_child(root, text_layer_get_layer(s_topbar));

  // LIVE overlay
  s_live_bar = text_layer_create(GRect(0, 0, w, 16));
  text_layer_set_font(s_live_bar, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD));
  text_layer_set_text_alignment(s_live_bar, GTextAlignmentCenter);
#ifdef PBL_COLOR
  text_layer_set_background_color(s_live_bar, GColorRed);
  text_layer_set_text_color(s_live_bar, GColorWhite);
#endif
  text_layer_set_text(s_live_bar, " LIVE");
  layer_set_hidden(text_layer_get_layer(s_live_bar), true);
  layer_add_child(root, text_layer_get_layer(s_live_bar));

  // Scroll
  s_scroll_layer = scroll_layer_create(GRect(0, 16, w, h - 16));
  scroll_layer_set_callbacks(s_scroll_layer, (ScrollLayerCallbacks){
    .click_config_provider = scroll_click_config
  });
  scroll_layer_set_click_config_onto_window(s_scroll_layer, window);

  // Content layer (custom draw)
  s_content_layer = layer_create(GRect(0, 0, w, 500));
  layer_set_update_proc(s_content_layer, content_draw);
  scroll_layer_add_child(s_scroll_layer, s_content_layer);
  scroll_layer_set_content_size(s_scroll_layer, GSize(w, 500));
  layer_add_child(root, scroll_layer_get_layer(s_scroll_layer));

  messaging_send_command(CMD_REQUEST_DETAIL, s_current_index);
}

static void window_unload(Window *window) {
  if (s_live_mode) {
    messaging_send_command(CMD_STOP_LIVE, s_current_index);
    s_live_mode = false;
  }
  text_layer_destroy(s_topbar); s_topbar = NULL;
  text_layer_destroy(s_live_bar); s_live_bar = NULL;
  layer_destroy(s_content_layer); s_content_layer = NULL;
  scroll_layer_destroy(s_scroll_layer); s_scroll_layer = NULL;
  s_window = NULL;
}

void window_detail_push(int symbol_index) {
  s_current_index = symbol_index;
  s_window = window_create();
#ifdef PBL_COLOR
  window_set_background_color(s_window, GColorBlack);
#endif
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load, .unload = window_unload
  });
  window_stack_push(s_window, true);
}

void ui_refresh_detail(int symbol_index) {
  if (s_content_layer && s_current_index == symbol_index) {
    layer_mark_dirty(s_content_layer);
    update_topbar();
    if (s_scroll_layer && s_window) {
      GRect bounds = layer_get_bounds(window_get_root_layer(s_window));
      layer_set_frame(s_content_layer, GRect(0, 0, bounds.size.w, s_content_height));
      scroll_layer_set_content_size(s_scroll_layer,
        GSize(bounds.size.w, s_content_height));
    }
  }
}

void ui_refresh_chart(void) { }
