#pragma once
#include <pebble.h>

// =============================================
// Message keys — match CloudPebble Settings order
// =============================================
#ifndef MESSAGE_KEY_Command
#define MESSAGE_KEY_Command          0
#define MESSAGE_KEY_SymbolIndex      1
#define MESSAGE_KEY_SymbolName       2
#define MESSAGE_KEY_CompanyName      3
#define MESSAGE_KEY_Price            4
#define MESSAGE_KEY_DayOpen          5
#define MESSAGE_KEY_DayHigh          6
#define MESSAGE_KEY_DayLow           7
#define MESSAGE_KEY_PrevClose        8
#define MESSAGE_KEY_Change           9
#define MESSAGE_KEY_ChangePercent   10
#define MESSAGE_KEY_AlertTriggered  11
#define MESSAGE_KEY_AlertSymbol     12
#define MESSAGE_KEY_AlertMessage    13
#define MESSAGE_KEY_AlertType       14
#define MESSAGE_KEY_AlertThreshold  15
#define MESSAGE_KEY_NewsHeadline    16
#define MESSAGE_KEY_NewsSource      17
#define MESSAGE_KEY_NewsSymbol      18
#define MESSAGE_KEY_WatchlistCount  19
#define MESSAGE_KEY_PollInterval    20
#define MESSAGE_KEY_VibePattern     21
#define MESSAGE_KEY_LastUpdate      22
#define MESSAGE_KEY_ErrorMessage    23
#endif

// =============================================
// Constants
// =============================================
#define MAX_SYMBOLS        20
#define SYMBOL_NAME_LEN    8
#define COMPANY_NAME_LEN   24
#define PRICE_STR_LEN      16
#define ALERT_MSG_LEN      40
#define NEWS_HEADLINE_LEN  64
#define NEWS_SOURCE_LEN    20
#define TIME_STR_LEN       20

// Chart constants
#define CHART_MAX_POINTS   48
#define CHART_HEIGHT       50
#define CHART_Y_OFFSET     0   // set dynamically based on screen

// =============================================
// Persist keys
// =============================================
#define PERSIST_KEY_WATCHLIST_COUNT   100
#define PERSIST_KEY_POLL_INTERVAL     102
#define PERSIST_KEY_VIBE_PATTERN      103
#define PERSIST_KEY_SYMBOL_BASE       10
#define PERSIST_KEY_PRICE_BASE        30
#define PERSIST_KEY_ALERT_TYPE_BASE   50
#define PERSIST_KEY_ALERT_THRESH_BASE 70
#define PERSIST_KEY_ALERT2_TYPE_BASE  150
#define PERSIST_KEY_ALERT2_THRESH_BASE 170
#define PERSIST_KEY_ENTRY_PRICE_BASE  190
#define PERSIST_KEY_TARGET_PRICE_BASE 210
#define PERSIST_KEY_ALERT_COUNT_BASE  230

// =============================================
// Commands watch -> phone
// =============================================
#define CMD_REQUEST_REFRESH     0
#define CMD_REQUEST_DETAIL      1
#define CMD_REQUEST_NEWS        2
#define CMD_REQUEST_ACK_ALERT   3
#define CMD_START_LIVE          4   // start 1s polling for symbol
#define CMD_STOP_LIVE           5   // stop 1s polling
#define CMD_REQUEST_CHART       6   // request chart data for symbol

// =============================================
// Commands phone -> watch
// =============================================
#define CMD_QUOTE_DATA         10
#define CMD_ALERT_TRIGGERED    11
#define CMD_NEWS_ITEM          12
#define CMD_STATUS_MSG         13
#define CMD_CONFIG_UPDATED     14
#define CMD_CHART_DATA         15   // chart price points batch

// =============================================
// Alert types
// =============================================
#define ALERT_NONE       0
#define ALERT_ABOVE      1
#define ALERT_BELOW      2
#define ALERT_PCT_CHANGE 3

// =============================================
// Vibe patterns
// =============================================
#define VIBE_SHORT       0
#define VIBE_LONG        1
#define VIBE_DOUBLE      2
#define VIBE_CUSTOM      3

// =============================================
// Chart range options (cycled with DOWN button)
// =============================================
#define CHART_RANGE_1D   0
#define CHART_RANGE_5D   1
#define CHART_RANGE_1M   2
#define CHART_RANGE_3M   3
#define CHART_RANGE_COUNT 4

// =============================================
// Data structures
// =============================================

typedef struct {
  char     symbol[SYMBOL_NAME_LEN];
  char     company[COMPANY_NAME_LEN];
  int32_t  price;
  int32_t  day_open;
  int32_t  day_high;
  int32_t  day_low;
  int32_t  prev_close;
  int32_t  change;
  int16_t  change_pct;
  uint8_t  alert_type;      // primary alert
  int32_t  alert_threshold;
  uint8_t  alert_type2;     // second alert (0 if none)
  int32_t  alert_threshold2;
  uint8_t  alert_count;     // total alert count (may be > 2)
  bool     alert_triggered;
  char     alert_msg[ALERT_MSG_LEN];
  int32_t  entry_price;
  int32_t  target_price;
} StockData;

typedef struct {
  StockData stocks[MAX_SYMBOLS];
  uint8_t   count;
  uint8_t   poll_interval;
  uint8_t   vibe_pattern;
  bool      has_config;
  bool      is_demo;
  char      last_update[TIME_STR_LEN];
} AppState;

// Chart data for detail view (stored per-display, not per-symbol)
typedef struct {
  int32_t  points[CHART_MAX_POINTS];  // prices in cents
  uint8_t  num_points;
  int32_t  min_price;
  int32_t  max_price;
  uint8_t  range;       // CHART_RANGE_*
} ChartData;

extern AppState g_state;
extern ChartData g_chart;  // single chart buffer, used by detail window

// =============================================
// Module declarations
// =============================================
void storage_load_state(void);
void storage_save_state(void);
void storage_save_symbol(int index);

void messaging_init(void);
void messaging_deinit(void);
void messaging_send_command(int command, int symbol_index);

void alerts_handle_triggered(const char *symbol, const char *message);
void alerts_fire_vibe(void);

void window_main_menu_push(void);
void window_watchlist_push(void);
void window_detail_push(int symbol_index);
void window_alerts_push(void);
void window_news_push(void);

void ui_refresh_watchlist(void);
void ui_refresh_detail(int symbol_index);
void ui_refresh_chart(void);
void ui_add_news_item(const char *symbol, const char *headline,
                      const char *source);
