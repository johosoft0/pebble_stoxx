// =============================================
// Polling Engine v5 — live mode + chart support
// =============================================

var settings = require('./settings');
var finnhub  = require('./finnhub');
var msg      = require('./messaging');

var _timer = null;
var _currentFetchIndex = 0;
var _alertState = {};

// Live mode: 1s polling for a single symbol
var _liveTimer = null;
var _liveIndex = -1;

// =============================================
// Price cache
// =============================================
function cachePrice(d) {
  try {
    var raw = localStorage.getItem('pebbleStocksLastPrices');
    var c = raw ? JSON.parse(raw) : {};
    c[d.symbol] = { price:d.price, change:d.change, changePct:d.changePct,
      dayHigh:d.dayHigh, dayLow:d.dayLow, dayOpen:d.dayOpen,
      prevClose:d.prevClose, company:d.company||'' };
    localStorage.setItem('pebbleStocksLastPrices', JSON.stringify(c));
    localStorage.setItem('pebbleStocksLastUpdateTime',
      new Date().toLocaleTimeString([], {hour:'numeric',minute:'2-digit'}));
  } catch(e) {}
}

function sendCachedPrices() {
  try {
    var raw = localStorage.getItem('pebbleStocksLastPrices');
    if (!raw) return;
    var c = JSON.parse(raw);
    var count = settings.getSymbolCount();
    for (var i = 0; i < count; i++) {
      var sym = settings.getSymbolName(i);
      var p = c[sym];
      if (p && p.price) {
        msg.sendQuote({ index:i, symbol:sym, company:p.company||'',
          price:p.price, dayOpen:p.dayOpen||0, dayHigh:p.dayHigh||0,
          dayLow:p.dayLow||0, prevClose:p.prevClose||0,
          change:p.change||0, changePct:p.changePct||0 });
      }
    }
  } catch(e) {}
}

// =============================================
// Alert checking (multi-alert)
// =============================================
function checkSingleAlert(d, a, ai) {
  if (!a || a.type === 0) return;
  var key = d.symbol + ':' + ai;
  if (!_alertState[key]) _alertState[key] = { triggered:false, lastAlertTime:0 };
  var s = _alertState[key];
  var triggered = false, message = '';

  switch (a.type) {
    case 1:
      if (d.price >= a.threshold) {
        triggered = true;
        message = 'Above $'+(a.threshold/100).toFixed(2)+' @ $'+(d.price/100).toFixed(2);
      } break;
    case 2:
      if (d.price > 0 && d.price <= a.threshold) {
        triggered = true;
        message = 'Below $'+(a.threshold/100).toFixed(2)+' @ $'+(d.price/100).toFixed(2);
      } break;
    case 3:
      if (d.changePct !== 0 && Math.abs(d.changePct) >= Math.abs(a.threshold)) {
        triggered = true;
        message = 'Change '+(d.changePct/100).toFixed(2)+'%';
      } break;
  }

  if (triggered) {
    var now = Date.now(), fire = false;
    switch (a.repeat||0) {
      case 0: if (!s.triggered) fire=true; break;
      case 1: fire=true; break;
      case 2: if (!s.triggered || (now-s.lastAlertTime)>=(a.cooldown||5)*60000) fire=true; break;
    }
    if (fire) { s.triggered=true; s.lastAlertTime=now; msg.sendAlert(d.symbol, message); }
  } else { s.triggered = false; }
}

function checkAlerts(d) {
  var alerts = settings.getAlerts(d.index);
  for (var i = 0; i < alerts.length; i++) checkSingleAlert(d, alerts[i], i);
}

// =============================================
// Normal polling
// =============================================
function fetchNext() {
  var count = settings.getSymbolCount();
  if (count === 0) return;
  if (_currentFetchIndex >= count) _currentFetchIndex = 0;
  var idx = _currentFetchIndex++;
  finnhub.fetchQuote(idx, function(err, d) {
    if (err) return;
    msg.sendQuote(d); cachePrice(d); checkAlerts(d);
  });
}

function refreshAll() {
  var count = settings.getSymbolCount();
  for (var i = 0; i < count; i++) {
    (function(idx) {
      setTimeout(function() {
        finnhub.fetchQuoteWithCompany(idx, function(err, d) {
          if (err) return;
          msg.sendQuote(d); cachePrice(d); checkAlerts(d);
        });
      }, idx * 300);
    })(i);
  }
}

function refreshSymbol(index) {
  finnhub.fetchQuoteWithCompany(index, function(err, d) {
    if (err) return;
    msg.sendQuote(d); cachePrice(d); checkAlerts(d);
  });
}

// =============================================
// Live mode (1s for single symbol)
// =============================================
function startLive(symbolIndex) {
  stopLive();
  _liveIndex = symbolIndex;
  console.log('LIVE mode: symbol ' + symbolIndex);

  // Immediate fetch
  finnhub.fetchQuote(symbolIndex, function(err, d) {
    if (err) return;
    msg.sendQuote(d); cachePrice(d);
  });

  _liveTimer = setInterval(function() {
    finnhub.fetchQuote(_liveIndex, function(err, d) {
      if (err) return;
      msg.sendQuote(d); cachePrice(d);
    });
  }, 1000);
}

function stopLive() {
  if (_liveTimer) {
    clearInterval(_liveTimer);
    _liveTimer = null;
    console.log('LIVE mode stopped');
  }
  _liveIndex = -1;
}

// =============================================
// Chart data request
// =============================================
function requestChart(symbolIndex, range) {
  console.log('Chart request: symbol ' + symbolIndex + ' range ' + range);
  finnhub.fetchCandles(symbolIndex, range, function(err, data) {
    if (err) {
      console.log('Chart error: ' + err);
      return;
    }
    msg.sendChartData(data.range, data.points);
  });
}

// =============================================
// Start/stop
// =============================================
function start() {
  if (!settings.hasConfig()) return;
  stop();
  var ms = settings.getPollIntervalMs();
  console.log('Poll: ' + ms + 'ms, ' + settings.getSymbolCount() + ' symbols');
  refreshAll();
  if (ms <= 10000) _timer = setInterval(fetchNext, ms);
  else _timer = setInterval(refreshAll, ms);
}

function stop() {
  if (_timer) { clearInterval(_timer); _timer = null; }
  _currentFetchIndex = 0;
}

module.exports = {
  start: start, stop: stop,
  refreshAll: refreshAll, refreshSymbol: refreshSymbol,
  sendCachedPrices: sendCachedPrices,
  startLive: startLive, stopLive: stopLive,
  requestChart: requestChart
};
