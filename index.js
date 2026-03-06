// =============================================
// PebbleStocks — Entry Point v7
// =============================================

var config   = require('./config_page');
var finnhub  = require('./finnhub');
var polling  = require('./polling');
var settings = require('./settings');
var msg      = require('./messaging');
var K        = msg.K;

Pebble.addEventListener('ready', function(e) {
  console.log('PebbleStocks JS ready');
  settings.load();
  if (settings.hasConfig()) {
    msg.sendConfigToWatch();
    finnhub.preloadCompanyNames();
    polling.sendCachedPrices();
    polling.start();
  }
});

Pebble.addEventListener('appmessage', function(e) {
  var p = e.payload;
  var cmd = p[K.Command] || p[String(K.Command)] || 0;
  var idx = p[K.SymbolIndex] || p[String(K.SymbolIndex)] || 0;

  console.log('Watch cmd=' + cmd + ' idx=' + idx);

  switch (cmd) {
    case 0: polling.refreshAll(); break;
    case 1: polling.refreshSymbol(idx); break;
    case 2: // NEWS
      if (idx === 99) {
        // Use settings to determine which news to fetch
        fetchNewsPerSettings();
      } else {
        // Fetch for specific symbol
        finnhub.fetchNews(idx);
      }
      break;
    case 3: break;
    case 4: polling.startLive(idx); break;
    case 5: polling.stopLive(); break;
    case 6: // CHART
      var range = p[K.AlertType] || p[String(K.AlertType)] || 0;
      console.log('Chart: sym=' + idx + ' range=' + range);
      polling.requestChart(idx, range);
      break;
  }
});

function fetchNewsPerSettings() {
  var newsList = settings.getNewsSymbols();
  console.log('News prefs: ' + JSON.stringify(newsList));

  if (!newsList || newsList.length === 0) {
    // Nothing checked — fetch general market news as default
    finnhub.fetchMarketNews();
    return;
  }

  for (var i = 0; i < newsList.length; i++) {
    if (newsList[i] === '*') {
      finnhub.fetchMarketNews();
    } else {
      var count = settings.getSymbolCount();
      for (var j = 0; j < count; j++) {
        if (settings.getSymbolName(j) === newsList[i]) {
          finnhub.fetchNews(j);
          break;
        }
      }
    }
  }
}

Pebble.addEventListener('showConfiguration', function() {
  if (settings.hasConfig()) polling.refreshAll();
  Pebble.openURL(config.buildDataUri());
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response || e.response === '') return;
  try {
    var d = JSON.parse(decodeURIComponent(e.response));
    console.log('Config: ' + d.symbols.length + ' symbols');
    settings.applyFromConfig(d);
    settings.save();
    msg.sendConfigToWatch();
    polling.stop();
    if (settings.hasConfig()) {
      finnhub.preloadCompanyNames();
      setTimeout(function() { polling.start(); }, 600);
    }
  } catch (err) {
    console.log('CONFIG ERROR: ' + err);
  }
});
