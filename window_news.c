#include "pebblestocks.h"

// =============================================
// News v6 — dark theme with blue accents
// =============================================
static Window    *s_window;
static MenuLayer *s_menu_layer;

static Window      *s_detail_window;
static ScrollLayer *s_detail_scroll;
static TextLayer   *s_detail_text;
#define NEWS_DETAIL_BUF 200
static char s_detail_buf[NEWS_DETAIL_BUF];

#define MAX_NEWS_ITEMS 10

typedef struct {
  char symbol[SYMBOL_NAME_LEN];
  char headline[NEWS_HEADLINE_LEN];
  char source[NEWS_SOURCE_LEN];
  bool used;
} NewsItem;

static NewsItem s_news[MAX_NEWS_ITEMS];
static int s_news_count = 0;
static int s_news_write_idx = 0;

void ui_add_news_item(const char *symbol, const char *headline,
                      const char *source) {
  NewsItem *item = &s_news[s_news_write_idx];
  strncpy(item->symbol, symbol, SYMBOL_NAME_LEN - 1);
  item->symbol[SYMBOL_NAME_LEN - 1] = '\0';
  strncpy(item->headline, headline, NEWS_HEADLINE_LEN - 1);
  item->headline[NEWS_HEADLINE_LEN - 1] = '\0';
  strncpy(item->source, source, NEWS_SOURCE_LEN - 1);
  item->source[NEWS_SOURCE_LEN - 1] = '\0';
  item->used = true;
  s_news_write_idx = (s_news_write_idx + 1) % MAX_NEWS_ITEMS;
  if (s_news_count < MAX_NEWS_ITEMS) s_news_count++;
  if (s_menu_layer) menu_layer_reload_data(s_menu_layer);
}

static NewsItem *get_news_item(int idx) {
  if (idx >= s_news_count) return NULL;
  int actual = (s_news_write_idx - 1 - idx + MAX_NEWS_ITEMS) % MAX_NEWS_ITEMS;
  return &s_news[actual];
}

// Detail window
static void detail_load(Window *w) {
  Layer *root = window_get_root_layer(w);
  GRect bounds = layer_get_bounds(root);
  s_detail_scroll = scroll_layer_create(bounds);
  scroll_layer_set_click_config_onto_window(s_detail_scroll, w);
  s_detail_text = text_layer_create(GRect(5, 0, bounds.size.w - 10, 2000));
  text_layer_set_font(s_detail_text, fonts_get_system_font(FONT_KEY_GOTHIC_24));
  text_layer_set_text(s_detail_text, s_detail_buf);
  text_layer_set_overflow_mode(s_detail_text, GTextOverflowModeWordWrap);
#ifdef PBL_COLOR
  text_layer_set_background_color(s_detail_text, GColorBlack);
  text_layer_set_text_color(s_detail_text, GColorWhite);
#endif
  GSize cs = text_layer_get_content_size(s_detail_text);
  cs.h += 10;
  text_layer_set_size(s_detail_text, GSize(bounds.size.w - 10, cs.h));
  scroll_layer_set_content_size(s_detail_scroll, GSize(bounds.size.w, cs.h));
  scroll_layer_add_child(s_detail_scroll, text_layer_get_layer(s_detail_text));
  layer_add_child(root, scroll_layer_get_layer(s_detail_scroll));
}

static void detail_unload(Window *w) {
  text_layer_destroy(s_detail_text);
  scroll_layer_destroy(s_detail_scroll);
  s_detail_text = NULL; s_detail_scroll = NULL; s_detail_window = NULL;
}

static void push_detail(NewsItem *item) {
  if (!item) return;
  snprintf(s_detail_buf, NEWS_DETAIL_BUF, "%s\n\n%s\n\nSource: %s",
           item->symbol, item->headline, item->source);
  s_detail_window = window_create();
#ifdef PBL_COLOR
  window_set_background_color(s_detail_window, GColorBlack);
#endif
  window_set_window_handlers(s_detail_window, (WindowHandlers){
    .load = detail_load, .unload = detail_unload });
  window_stack_push(s_detail_window, true);
}

// Menu callbacks
static uint16_t menu_get_num_rows(MenuLayer *l, uint16_t s, void *d) {
  return s_news_count > 0 ? s_news_count : 1;
}

static int16_t menu_get_cell_height(MenuLayer *l, MenuIndex *i, void *d) {
  return 56;
}

static void menu_draw_row(GContext *ctx, const Layer *cell_layer,
                           MenuIndex *cell_index, void *data) {
  GRect b = layer_get_bounds(cell_layer);
  bool sel = menu_layer_get_selected_index(s_menu_layer).row == cell_index->row;

  if (s_news_count == 0) {
#ifdef PBL_COLOR
    graphics_context_set_text_color(ctx, GColorDarkGray);
#endif
    graphics_draw_text(ctx, "Loading news...",
      fonts_get_system_font(FONT_KEY_GOTHIC_18),
      GRect(6, 12, b.size.w - 12, 24),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
    return;
  }

  NewsItem *item = get_news_item(cell_index->row);
  if (!item || !item->used) return;

  // Blue accent bar
#ifdef PBL_COLOR
  graphics_context_set_fill_color(ctx, sel ? GColorBlack : GColorVividCerulean);
  graphics_fill_rect(ctx, GRect(0, 2, 3, b.size.h - 4), 0, GCornerNone);
#endif

  // Symbol + source (top line)
  char top[32];
  snprintf(top, sizeof(top), "%s  %s", item->symbol, item->source);
#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, sel ? GColorDarkGray : GColorVividCerulean);
#endif
  graphics_draw_text(ctx, top,
    fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),
    GRect(8, 0, b.size.w - 12, 16),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  // Headline (second line, wrapping)
#ifdef PBL_COLOR
  graphics_context_set_text_color(ctx, sel ? GColorBlack : GColorWhite);
#endif
  graphics_draw_text(ctx, item->headline,
    fonts_get_system_font(FONT_KEY_GOTHIC_18),
    GRect(8, 16, b.size.w - 12, 36),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  // Separator
#ifdef PBL_COLOR
  graphics_context_set_stroke_color(ctx, GColorDarkGray);
  graphics_draw_line(ctx, GPoint(8, b.size.h - 1), GPoint(b.size.w - 8, b.size.h - 1));
#endif
}

static void menu_select_click(MenuLayer *l, MenuIndex *i, void *d) {
  if (s_news_count == 0) return;
  push_detail(get_news_item(i->row));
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

void window_news_push(void) {
  s_window = window_create();
#ifdef PBL_COLOR
  window_set_background_color(s_window, GColorBlack);
#endif
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load, .unload = window_unload });
  window_stack_push(s_window, true);
}
