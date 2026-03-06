#pragma once
#include "pebblestocks.h"

// =============================================
// Format price from cents to string: 18945 -> "$189.45"
// =============================================
static inline void format_price(char *buf, int buf_len, int32_t price_cents) {
  bool negative = price_cents < 0;
  if (negative) price_cents = -price_cents;
  int dollars = price_cents / 100;
  int cents   = price_cents % 100;
  snprintf(buf, buf_len, "%s$%d.%02d", negative ? "-" : "", dollars, cents);
}

// =============================================
// Format change: 295 -> "+$2.95", -150 -> "-$1.50"
// =============================================
static inline void format_change(char *buf, int buf_len, int32_t change_cents) {
  bool negative = change_cents < 0;
  if (negative) change_cents = -change_cents;
  int dollars = change_cents / 100;
  int cents   = change_cents % 100;
  snprintf(buf, buf_len, "%s$%d.%02d", negative ? "-" : "+", dollars, cents);
}

// =============================================
// Format percent: 158 -> "+1.58%", -42 -> "-0.42%"
// =============================================
static inline void format_percent(char *buf, int buf_len, int16_t pct_hundredths) {
  bool negative = pct_hundredths < 0;
  if (negative) pct_hundredths = -pct_hundredths;
  int whole = pct_hundredths / 100;
  int frac  = pct_hundredths % 100;
  snprintf(buf, buf_len, "%s%d.%02d%%", negative ? "-" : "+", whole, frac);
}

// =============================================
// Format alert description: "Above $200.00" etc.
// =============================================
static inline void format_alert(char *buf, int buf_len,
                                 uint8_t type, int32_t threshold) {
  char price_buf[PRICE_STR_LEN];
  switch (type) {
    case ALERT_ABOVE:
      format_price(price_buf, sizeof(price_buf), threshold);
      snprintf(buf, buf_len, "Above %s", price_buf);
      break;
    case ALERT_BELOW:
      format_price(price_buf, sizeof(price_buf), threshold);
      snprintf(buf, buf_len, "Below %s", price_buf);
      break;
    case ALERT_PCT_CHANGE:
      format_percent(price_buf, sizeof(price_buf), (int16_t)threshold);
      snprintf(buf, buf_len, "Chg %s", price_buf);
      break;
    default:
      snprintf(buf, buf_len, "None");
      break;
  }
}
