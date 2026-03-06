# PebbleStocks — CloudPebble Setup Guide

## Step 1: Project Settings

In your new empty project, go to **Settings** (left sidebar) and configure:

### App Kind
- **App Kind**: Watchapp (NOT watchface)

### Capabilities
- Check: **Configurable**

### JS Handling
- Set to: **CommonJS-style**

### Message Keys
Add these keys one per line (the order matters — CloudPebble assigns integer IDs automatically):

```
Command
SymbolIndex
SymbolName
CompanyName
Price
DayOpen
DayHigh
DayLow
PrevClose
Change
ChangePercent
AlertTriggered
AlertSymbol
AlertMessage
AlertType
AlertThreshold
NewsHeadline
NewsSource
NewsSymbol
WatchlistCount
PollInterval
VibePattern
LastUpdate
ErrorMessage
```

### Platforms
Check all that you want to support:
- [x] Aplite
- [x] Basalt
- [x] Chalk
- [x] Diorite

Click **Save** at the bottom.

---

## Step 2: Create Source Files

In CloudPebble, click **Add New** in the left sidebar to create each file.
Set the **Target** to "App" for all files (not "Background Worker").

### File creation order (create them in this order):

| # | Filename | Type | Notes |
|---|----------|------|-------|
| 1 | `pebblestocks.h` | Header | Shared types & declarations |
| 2 | `format_helpers.h` | Header | Price formatting functions |
| 3 | `main.c` | C Source | Entry point (tiny) |
| 4 | `storage.c` | C Source | Persistent storage |
| 5 | `messaging.c` | C Source | AppMessage handlers |
| 6 | `alerts.c` | C Source | Vibration & alert popup |
| 7 | `window_main_menu.c` | C Source | Main menu screen |
| 8 | `window_watchlist.c` | C Source | Price list screen |
| 9 | `window_detail.c` | C Source | Quote detail screen |
| 10 | `window_alerts.c` | C Source | Alerts list screen |
| 11 | `window_news.c` | C Source | News list screen |

Then add JS files (these go under the JS section):

| # | Filename | Type | Notes |
|---|----------|------|-------|
| 12 | `index.js` | JS (entry point) | Orchestrator |
| 13 | `settings.js` | JS | localStorage manager |
| 14 | `finnhub.js` | JS | API calls |
| 15 | `messaging.js` | JS | sendAppMessage queue |
| 16 | `polling.js` | JS | Timer & alert checking |
| 17 | `config_page.js` | JS | Data URI config builder |

---

## IMPORTANT: CloudPebble File Structure Note

CloudPebble puts all C files flat in `src/c/` — there are no subdirectories
in the editor. But the compiler sees them all, so our multi-file approach
works perfectly. The `#include` paths just need to be adjusted since
everything is at the same level.

In the files below, all `#include` directives use **flat paths** like:
```c
#include "pebblestocks.h"      // NOT "../pebblestocks.h"
#include "format_helpers.h"    // NOT "../modules/format_helpers.h"
```

This is the key difference from the local SDK version.

---

## Step 3: Copy File Contents

Copy the contents of each file below into the corresponding CloudPebble file.
The files are presented in creation order.

**IMPORTANT**: After pasting all files, do a test build (click Build/Run).
Fix any issues one file at a time — the modular design means errors will
point to a specific file.

---

## Notes on Testing

1. **First build**: Expect it to compile but show "Setup Required" on the emulator
   (no config yet)
2. **Config page**: Click the gear icon in the emulator/phone app to open settings
3. **API key**: Get a free key at finnhub.io to test live data
4. **Emulator**: Use `basalt` (Pebble Time) emulator for color support
