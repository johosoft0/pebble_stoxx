#include "pebblestocks.h"

AppState g_state;
ChartData g_chart;

// =============================================
// Demo data — shown when no API key configured
// Two dummy stocks + instructions entry
// =============================================
static void load_demo_data(void) {
  g_state.count = 3;
  g_state.has_config = false;
  g_state.is_demo = true;

  // Demo stock 1: AAPL
  StockData *s0 = &g_state.stocks[0];
  strncpy(s0->symbol, "AAPL", SYMBOL_NAME_LEN);
  strncpy(s0->company, "Apple Inc.", COMPANY_NAME_LEN);
  s0->price = 19234;     // $192.34
  s0->day_open = 19150;
  s0->day_high = 19380;
  s0->day_low = 19090;
  s0->prev_close = 19100;
  s0->change = 134;      // +$1.34
  s0->change_pct = 70;   // +0.70%
  s0->entry_price = 17500;
  s0->target_price = 22000;
  s0->alert_type = ALERT_ABOVE;
  s0->alert_threshold = 20000;
  s0->alert_type2 = ALERT_BELOW;
  s0->alert_threshold2 = 18000;
  s0->alert_count = 2;

  // Demo stock 2: MSFT
  StockData *s1 = &g_state.stocks[1];
  strncpy(s1->symbol, "MSFT", SYMBOL_NAME_LEN);
  strncpy(s1->company, "Microsoft Corp", COMPANY_NAME_LEN);
  s1->price = 42156;     // $421.56
  s1->day_open = 42300;
  s1->day_high = 42450;
  s1->day_low = 41980;
  s1->prev_close = 42300;
  s1->change = -144;     // -$1.44
  s1->change_pct = -34;  // -0.34%
  s1->entry_price = 38000;
  s1->target_price = 45000;
  s1->alert_type = ALERT_ABOVE;
  s1->alert_threshold = 43000;
  s1->alert_count = 1;

  // Demo stock 3: Instructions
  StockData *s2 = &g_state.stocks[2];
  strncpy(s2->symbol, "SETUP", SYMBOL_NAME_LEN);
  strncpy(s2->company, "Get Started", COMPANY_NAME_LEN);
  s2->price = 0;
  s2->alert_count = 0;

  strncpy(g_state.last_update, "DEMO", TIME_STR_LEN);
}

static void init(void) {
  memset(&g_chart, 0, sizeof(ChartData));
  storage_load_state();

  if (!g_state.has_config && g_state.count == 0) {
    load_demo_data();
  }

  messaging_init();
  window_main_menu_push();
}

static void deinit(void) {
  if (!g_state.is_demo) {
    storage_save_state();
  }
  messaging_deinit();
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
