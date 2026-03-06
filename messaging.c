#include "pebblestocks.h"

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  Tuple *cmd_t = dict_find(iter, MESSAGE_KEY_Command);
  if (!cmd_t) return;
  int command = cmd_t->value->int32;

  switch (command) {

    case CMD_QUOTE_DATA: {
      Tuple *idx_t     = dict_find(iter, MESSAGE_KEY_SymbolIndex);
      Tuple *sym_t     = dict_find(iter, MESSAGE_KEY_SymbolName);
      Tuple *comp_t    = dict_find(iter, MESSAGE_KEY_CompanyName);
      Tuple *price_t   = dict_find(iter, MESSAGE_KEY_Price);
      Tuple *open_t    = dict_find(iter, MESSAGE_KEY_DayOpen);
      Tuple *high_t    = dict_find(iter, MESSAGE_KEY_DayHigh);
      Tuple *low_t     = dict_find(iter, MESSAGE_KEY_DayLow);
      Tuple *pc_t      = dict_find(iter, MESSAGE_KEY_PrevClose);
      Tuple *chg_t     = dict_find(iter, MESSAGE_KEY_Change);
      Tuple *pct_t     = dict_find(iter, MESSAGE_KEY_ChangePercent);
      Tuple *atype_t   = dict_find(iter, MESSAGE_KEY_AlertType);
      Tuple *athresh_t = dict_find(iter, MESSAGE_KEY_AlertThreshold);
      Tuple *acount_t  = dict_find(iter, MESSAGE_KEY_AlertTriggered);
      Tuple *update_t  = dict_find(iter, MESSAGE_KEY_LastUpdate);
      Tuple *alert2_t  = dict_find(iter, MESSAGE_KEY_ErrorMessage);

      if (!idx_t) break;
      int index = idx_t->value->int32;
      if (index < 0 || index >= MAX_SYMBOLS) break;

      StockData *s = &g_state.stocks[index];

      if (sym_t)
        strncpy(s->symbol, sym_t->value->cstring, SYMBOL_NAME_LEN - 1);
      if (comp_t)
        strncpy(s->company, comp_t->value->cstring, COMPANY_NAME_LEN - 1);
      if (price_t && price_t->value->int32 != 0)
        s->price = price_t->value->int32;
      if (open_t)    s->day_open   = open_t->value->int32;
      if (high_t)    s->day_high   = high_t->value->int32;
      if (low_t)     s->day_low    = low_t->value->int32;
      if (pc_t)      s->prev_close = pc_t->value->int32;
      if (chg_t)     s->change     = chg_t->value->int32;
      if (pct_t)     s->change_pct = (int16_t)pct_t->value->int32;
      if (atype_t)   s->alert_type = (uint8_t)atype_t->value->int32;
      if (athresh_t) s->alert_threshold = athresh_t->value->int32;
      if (acount_t)  s->alert_count = (uint8_t)acount_t->value->int32;

      // Parse alert2 from ErrorMessage: "type:threshold" e.g. "2:15000"
      s->alert_type2 = 0;
      s->alert_threshold2 = 0;
      if (alert2_t) {
        const char *a2 = alert2_t->value->cstring;
        int t2 = 0; int32_t th2 = 0; bool past_colon = false;
        for (int ci = 0; a2[ci] != '\0'; ci++) {
          if (a2[ci] == ':') { past_colon = true; continue; }
          if (a2[ci] >= '0' && a2[ci] <= '9') {
            if (!past_colon) t2 = t2 * 10 + (a2[ci] - '0');
            else th2 = th2 * 10 + (a2[ci] - '0');
          }
        }
        s->alert_type2 = (uint8_t)t2;
        s->alert_threshold2 = th2;
      }

      if (update_t) {
        const char *upd = update_t->value->cstring;
        // If Price is 0, this is a config message — LastUpdate carries "entry|target"
        if (price_t && price_t->value->int32 == 0 && upd[0] >= '0' && upd[0] <= '9') {
          // Parse "entry|target" e.g. "15000|22000"
          int32_t ep = 0, tp = 0; bool past_pipe = false;
          for (int ci = 0; upd[ci] != '\0'; ci++) {
            if (upd[ci] == '|') { past_pipe = true; continue; }
            if (upd[ci] >= '0' && upd[ci] <= '9') {
              if (!past_pipe) ep = ep * 10 + (upd[ci] - '0');
              else tp = tp * 10 + (upd[ci] - '0');
            }
          }
          s->entry_price = ep;
          s->target_price = tp;
        } else {
          // Normal time string from live quote
          strncpy(g_state.last_update, upd, TIME_STR_LEN - 1);
        }
      }

      storage_save_symbol(index);
      ui_refresh_watchlist();
      ui_refresh_detail(index);
      break;
    }

    case CMD_ALERT_TRIGGERED: {
      Tuple *sym_t = dict_find(iter, MESSAGE_KEY_AlertSymbol);
      Tuple *msg_t = dict_find(iter, MESSAGE_KEY_AlertMessage);
      const char *symbol  = sym_t ? sym_t->value->cstring : "???";
      const char *message = msg_t ? msg_t->value->cstring : "Alert!";

      for (int i = 0; i < g_state.count; i++) {
        if (strncmp(g_state.stocks[i].symbol, symbol, SYMBOL_NAME_LEN) == 0) {
          g_state.stocks[i].alert_triggered = true;
          strncpy(g_state.stocks[i].alert_msg, message, ALERT_MSG_LEN - 1);
          g_state.stocks[i].alert_msg[ALERT_MSG_LEN - 1] = '\0';
          break;
        }
      }
      alerts_handle_triggered(symbol, message);
      break;
    }

    case CMD_NEWS_ITEM: {
      Tuple *sym_t  = dict_find(iter, MESSAGE_KEY_NewsSymbol);
      Tuple *head_t = dict_find(iter, MESSAGE_KEY_NewsHeadline);
      Tuple *src_t  = dict_find(iter, MESSAGE_KEY_NewsSource);
      ui_add_news_item(
        sym_t  ? sym_t->value->cstring  : "",
        head_t ? head_t->value->cstring : "",
        src_t  ? src_t->value->cstring  : "");
      break;
    }

    case CMD_CONFIG_UPDATED: {
      Tuple *count_t = dict_find(iter, MESSAGE_KEY_WatchlistCount);
      Tuple *poll_t  = dict_find(iter, MESSAGE_KEY_PollInterval);
      Tuple *vibe_t  = dict_find(iter, MESSAGE_KEY_VibePattern);

      // Clear demo data when real config arrives
      if (g_state.is_demo) {
        memset(g_state.stocks, 0, sizeof(g_state.stocks));
        g_state.is_demo = false;
        g_state.last_update[0] = '\0';
      }

      if (count_t) g_state.count        = (uint8_t)count_t->value->int32;
      if (poll_t)  g_state.poll_interval = (uint8_t)poll_t->value->int32;
      if (vibe_t)  g_state.vibe_pattern  = (uint8_t)vibe_t->value->int32;
      g_state.has_config = true;
      APP_LOG(APP_LOG_LEVEL_INFO, "Config: %d symbols", g_state.count);
      storage_save_state();
      ui_refresh_watchlist();
      break;
    }

    case CMD_CHART_DATA: {
      // Chart data arrives as: ErrorMessage = "price1,price2,price3,..."
      // Plus AlertType = range, AlertThreshold = num_points
      Tuple *data_t  = dict_find(iter, MESSAGE_KEY_ErrorMessage);
      Tuple *range_t = dict_find(iter, MESSAGE_KEY_AlertType);

      if (range_t) g_chart.range = (uint8_t)range_t->value->int32;

      if (data_t) {
        // Parse comma-separated prices
        const char *str = data_t->value->cstring;
        g_chart.num_points = 0;
        g_chart.min_price = INT32_MAX;
        g_chart.max_price = INT32_MIN;

        int32_t val = 0;
        bool in_num = false;
        bool neg = false;

        for (int i = 0; str[i] != '\0' && g_chart.num_points < CHART_MAX_POINTS; i++) {
          char c = str[i];
          if (c == '-') { neg = true; continue; }
          if (c >= '0' && c <= '9') {
            val = val * 10 + (c - '0');
            in_num = true;
          } else if (c == ',' || c == ' ') {
            if (in_num) {
              if (neg) val = -val;
              g_chart.points[g_chart.num_points] = val;
              if (val < g_chart.min_price) g_chart.min_price = val;
              if (val > g_chart.max_price) g_chart.max_price = val;
              g_chart.num_points++;
              val = 0; in_num = false; neg = false;
            }
          }
        }
        // Last value
        if (in_num && g_chart.num_points < CHART_MAX_POINTS) {
          if (neg) val = -val;
          g_chart.points[g_chart.num_points] = val;
          if (val < g_chart.min_price) g_chart.min_price = val;
          if (val > g_chart.max_price) g_chart.max_price = val;
          g_chart.num_points++;
        }
      }

      ui_refresh_chart();
      break;
    }

    case CMD_STATUS_MSG: {
      Tuple *err_t = dict_find(iter, MESSAGE_KEY_ErrorMessage);
      if (err_t) APP_LOG(APP_LOG_LEVEL_WARNING, "Phone: %s", err_t->value->cstring);
      break;
    }
  }
}

static void inbox_dropped_handler(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Dropped: %d", (int)reason);
}
static void outbox_sent_handler(DictionaryIterator *iter, void *context) {}
static void outbox_failed_handler(DictionaryIterator *iter,
                                   AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox fail: %d", (int)reason);
}

void messaging_send_command(int command, int symbol_index) {
  DictionaryIterator *iter;
  AppMessageResult result = app_message_outbox_begin(&iter);
  if (result != APP_MSG_OK) return;
  dict_write_int32(iter, MESSAGE_KEY_Command, command);
  dict_write_int32(iter, MESSAGE_KEY_SymbolIndex, symbol_index);
  app_message_outbox_send();
}

void messaging_init(void) {
  app_message_register_inbox_received(inbox_received_handler);
  app_message_register_inbox_dropped(inbox_dropped_handler);
  app_message_register_outbox_sent(outbox_sent_handler);
  app_message_register_outbox_failed(outbox_failed_handler);
  app_message_open(1024, 256);
}

void messaging_deinit(void) {
  app_message_deregister_callbacks();
}
