#include "pebblestocks.h"

void storage_load_state(void) {
  memset(&g_state, 0, sizeof(AppState));

  if (!persist_exists(PERSIST_KEY_WATCHLIST_COUNT)) {
    g_state.has_config = false;
    g_state.is_demo = false;
    g_state.count = 0;
    g_state.poll_interval = 2;
    g_state.vibe_pattern = VIBE_DOUBLE;
    return;
  }

  g_state.has_config = true;
  g_state.is_demo = false;
  g_state.count = (uint8_t)persist_read_int(PERSIST_KEY_WATCHLIST_COUNT);
  if (g_state.count > MAX_SYMBOLS) g_state.count = MAX_SYMBOLS;

  g_state.poll_interval = persist_exists(PERSIST_KEY_POLL_INTERVAL)
    ? (uint8_t)persist_read_int(PERSIST_KEY_POLL_INTERVAL) : 2;
  g_state.vibe_pattern = persist_exists(PERSIST_KEY_VIBE_PATTERN)
    ? (uint8_t)persist_read_int(PERSIST_KEY_VIBE_PATTERN) : VIBE_DOUBLE;

  for (int i = 0; i < g_state.count; i++) {
    StockData *s = &g_state.stocks[i];

    if (persist_exists(PERSIST_KEY_SYMBOL_BASE + i))
      persist_read_string(PERSIST_KEY_SYMBOL_BASE + i, s->symbol, SYMBOL_NAME_LEN);
    if (persist_exists(PERSIST_KEY_PRICE_BASE + i))
      s->price = persist_read_int(PERSIST_KEY_PRICE_BASE + i);
    if (persist_exists(PERSIST_KEY_ALERT_TYPE_BASE + i))
      s->alert_type = (uint8_t)persist_read_int(PERSIST_KEY_ALERT_TYPE_BASE + i);
    if (persist_exists(PERSIST_KEY_ALERT_THRESH_BASE + i))
      s->alert_threshold = persist_read_int(PERSIST_KEY_ALERT_THRESH_BASE + i);
    if (persist_exists(PERSIST_KEY_ALERT2_TYPE_BASE + i))
      s->alert_type2 = (uint8_t)persist_read_int(PERSIST_KEY_ALERT2_TYPE_BASE + i);
    if (persist_exists(PERSIST_KEY_ALERT2_THRESH_BASE + i))
      s->alert_threshold2 = persist_read_int(PERSIST_KEY_ALERT2_THRESH_BASE + i);
    if (persist_exists(PERSIST_KEY_ENTRY_PRICE_BASE + i))
      s->entry_price = persist_read_int(PERSIST_KEY_ENTRY_PRICE_BASE + i);
    if (persist_exists(PERSIST_KEY_TARGET_PRICE_BASE + i))
      s->target_price = persist_read_int(PERSIST_KEY_TARGET_PRICE_BASE + i);
    if (persist_exists(PERSIST_KEY_ALERT_COUNT_BASE + i))
      s->alert_count = (uint8_t)persist_read_int(PERSIST_KEY_ALERT_COUNT_BASE + i);
  }
}

void storage_save_state(void) {
  persist_write_int(PERSIST_KEY_WATCHLIST_COUNT, g_state.count);
  persist_write_int(PERSIST_KEY_POLL_INTERVAL, g_state.poll_interval);
  persist_write_int(PERSIST_KEY_VIBE_PATTERN, g_state.vibe_pattern);
  for (int i = 0; i < g_state.count; i++) storage_save_symbol(i);
}

void storage_save_symbol(int index) {
  if (index < 0 || index >= g_state.count) return;
  StockData *s = &g_state.stocks[index];
  persist_write_string(PERSIST_KEY_SYMBOL_BASE + index, s->symbol);
  persist_write_int(PERSIST_KEY_PRICE_BASE + index, s->price);
  persist_write_int(PERSIST_KEY_ALERT_TYPE_BASE + index, s->alert_type);
  persist_write_int(PERSIST_KEY_ALERT_THRESH_BASE + index, s->alert_threshold);
  persist_write_int(PERSIST_KEY_ALERT2_TYPE_BASE + index, s->alert_type2);
  persist_write_int(PERSIST_KEY_ALERT2_THRESH_BASE + index, s->alert_threshold2);
  persist_write_int(PERSIST_KEY_ENTRY_PRICE_BASE + index, s->entry_price);
  persist_write_int(PERSIST_KEY_TARGET_PRICE_BASE + index, s->target_price);
  persist_write_int(PERSIST_KEY_ALERT_COUNT_BASE + index, s->alert_count);
}
