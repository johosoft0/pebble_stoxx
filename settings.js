// =============================================
// Settings Manager v4
// =============================================

var STORAGE_KEY = 'pebbleStocksSettings';

var _settings = {
  apiKey: '',
  symbols: [],        // [{name, alerts:[], entryPrice:0, targetPrice:0}]
  pollInterval: 2,
  vibePattern: 2,
  backgroundAlerts: true,
  newsSymbols: [],    // symbols to fetch news for, or ['*'] for market news
  newsEnabled: true
};

var POLL_MS = [1000, 10000, 60000, 600000, 3600000];

module.exports = {

  load: function() {
    try {
      var raw = localStorage.getItem(STORAGE_KEY);
      if (raw) {
        var parsed = JSON.parse(raw);
        for (var key in parsed) {
          if (parsed.hasOwnProperty(key)) {
            _settings[key] = parsed[key];
          }
        }
        // Migrate old single-alert format
        for (var i = 0; i < _settings.symbols.length; i++) {
          var s = _settings.symbols[i];
          if (!s.alerts) {
            s.alerts = [];
            if (s.alertType && s.alertType !== 0) {
              s.alerts.push({
                type: s.alertType,
                threshold: s.alertThreshold || 0,
                repeat: s.alertRepeat || 0,
                cooldown: s.alertCooldown || 5
              });
            }
            delete s.alertType; delete s.alertThreshold;
            delete s.alertRepeat; delete s.alertCooldown;
          }
          if (s.entryPrice === undefined) s.entryPrice = 0;
          if (s.targetPrice === undefined) s.targetPrice = 0;
        }
      }
    } catch (e) {
      console.log('Settings load error: ' + e);
    }
  },

  save: function() {
    try {
      localStorage.setItem(STORAGE_KEY, JSON.stringify(_settings));
    } catch (e) {
      console.log('Settings save error: ' + e);
    }
  },

  hasConfig: function() {
    return _settings.apiKey.length > 0 && _settings.symbols.length > 0;
  },

  getApiKey: function() { return _settings.apiKey; },
  getSymbols: function() { return _settings.symbols; },
  getSymbolCount: function() { return _settings.symbols.length; },

  getSymbolName: function(index) {
    if (index < 0 || index >= _settings.symbols.length) return '';
    return _settings.symbols[index].name;
  },

  getAlerts: function(index) {
    if (index < 0 || index >= _settings.symbols.length) return [];
    return _settings.symbols[index].alerts || [];
  },

  getPrimaryAlert: function(index) {
    var alerts = this.getAlerts(index);
    if (alerts.length === 0) return { type: 0, threshold: 0, repeat: 0, cooldown: 5 };
    return alerts[0];
  },

  getAlertCount: function(index) {
    return this.getAlerts(index).length;
  },

  getEntryPrice: function(index) {
    if (index < 0 || index >= _settings.symbols.length) return 0;
    return _settings.symbols[index].entryPrice || 0;
  },

  getTargetPrice: function(index) {
    if (index < 0 || index >= _settings.symbols.length) return 0;
    return _settings.symbols[index].targetPrice || 0;
  },

  getNewsSymbols: function() { return _settings.newsSymbols || []; },
  getNewsEnabled: function() { return _settings.newsEnabled !== false; },

  getPollIntervalMs: function() {
    var idx = _settings.pollInterval;
    if (idx < 0 || idx >= POLL_MS.length) idx = 2;
    return POLL_MS[idx];
  },

  getPollInterval: function() { return _settings.pollInterval; },
  getVibePattern: function() { return _settings.vibePattern; },
  getBackgroundAlerts: function() { return _settings.backgroundAlerts; },

  applyFromConfig: function(configData) {
    if (configData.apiKey !== undefined) _settings.apiKey = configData.apiKey;
    if (configData.symbols !== undefined) _settings.symbols = configData.symbols;
    if (configData.pollInterval !== undefined) _settings.pollInterval = configData.pollInterval;
    if (configData.vibePattern !== undefined) _settings.vibePattern = configData.vibePattern;
    if (configData.backgroundAlerts !== undefined) _settings.backgroundAlerts = configData.backgroundAlerts;
    if (configData.newsSymbols !== undefined) _settings.newsSymbols = configData.newsSymbols;
    if (configData.newsEnabled !== undefined) _settings.newsEnabled = configData.newsEnabled;
  },

  getRaw: function() {
    return JSON.parse(JSON.stringify(_settings));
  }
};
