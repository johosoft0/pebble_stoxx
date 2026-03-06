// =============================================
// Finnhub API Module
// =============================================

var settings = require('./settings');
var msg      = require('./messaging');

var BASE_URL = 'https://finnhub.io/api/v1';
var _companyCache = {};

function apiGet(endpoint, params, callback) {
  var apiKey = settings.getApiKey();
  if (!apiKey) return;
  var url = BASE_URL + endpoint + '?token=' + encodeURIComponent(apiKey);
  for (var key in params) {
    if (params.hasOwnProperty(key))
      url += '&' + key + '=' + encodeURIComponent(params[key]);
  }
  var xhr = new XMLHttpRequest();
  xhr.onload = function() {
    if (xhr.status === 200) {
      try { callback(null, JSON.parse(xhr.responseText)); }
      catch (e) { callback('Parse error', null); }
    } else if (xhr.status === 429) { callback('Rate limited', null); }
    else { callback('HTTP ' + xhr.status, null); }
  };
  xhr.onerror = function() { callback('Network error', null); };
  xhr.open('GET', url);
  xhr.send();
}

function fetchCompanyName(symbol, callback) {
  if (_companyCache[symbol]) { callback(null, _companyCache[symbol]); return; }
  apiGet('/stock/profile2', { symbol: symbol }, function(err, data) {
    if (err || !data || !data.name) { callback(null, symbol); return; }
    var name = data.name.substring(0, 22);
    _companyCache[symbol] = name;
    callback(null, name);
  });
}

function fetchQuote(symbolIndex, callback) {
  var sym = settings.getSymbolName(symbolIndex);
  if (!sym) return;
  apiGet('/quote', { symbol: sym }, function(err, data) {
    if (err) { if (callback) callback(err, null); return; }
    if (callback) callback(null, {
      index: symbolIndex, symbol: sym,
      company: _companyCache[sym] || '',
      price: Math.round((data.c || 0) * 100),
      dayOpen: Math.round((data.o || 0) * 100),
      dayHigh: Math.round((data.h || 0) * 100),
      dayLow: Math.round((data.l || 0) * 100),
      prevClose: Math.round((data.pc || 0) * 100),
      change: Math.round((data.d || 0) * 100),
      changePct: Math.round((data.dp || 0) * 100)
    });
  });
}

function fetchQuoteWithCompany(symbolIndex, callback) {
  var sym = settings.getSymbolName(symbolIndex);
  if (!sym) return;
  fetchCompanyName(sym, function(err, name) {
    fetchQuote(symbolIndex, function(qErr, result) {
      if (qErr) { if (callback) callback(qErr, null); return; }
      result.company = name || sym;
      if (callback) callback(null, result);
    });
  });
}

// =============================================
// News
// =============================================
function _fetchNewsForSymbol(sym) {
  var now = new Date();
  var ago = new Date(now.getTime() - 7 * 86400000);
  function ds(d) {
    return d.getFullYear() + '-' +
      String(d.getMonth()+1).padStart(2,'0') + '-' +
      String(d.getDate()).padStart(2,'0');
  }
  apiGet('/company-news', { symbol: sym, from: ds(ago), to: ds(now) },
    function(err, data) {
      if (err) { console.log('News error ' + sym + ': ' + err); return; }
      var count = Math.min(data.length, 4);
      for (var i = 0; i < count; i++) {
        msg.sendNewsItem(sym,
          (data[i].headline || '').substring(0, 60),
          (data[i].source || '').substring(0, 18));
      }
    });
}

function fetchNews(symbolIndex) {
  var sym = settings.getSymbolName(symbolIndex);
  if (!sym) return;
  _fetchNewsForSymbol(sym);
}

// Market news — fetch company news for major finance ETFs
// This gives actual market-relevant news, not general/politics
var MARKET_SYMS = ['SPY', 'QQQ', 'DIA'];

function fetchMarketNews() {
  console.log('Fetching market news via ETF company-news');
  for (var i = 0; i < MARKET_SYMS.length; i++) {
    (function(sym, delay) {
      setTimeout(function() { _fetchNewsForSymbol(sym); }, delay);
    })(MARKET_SYMS[i], i * 400);
  }
}

// =============================================
// Candles (kept for future)
// =============================================
function fetchCandles(symbolIndex, range, callback) {
  var sym = settings.getSymbolName(symbolIndex);
  if (!sym) return;
  var now = Math.floor(Date.now() / 1000);
  var from, resolution;
  switch (range) {
    case 0: from = now - 86400; resolution = '5'; break;
    case 1: from = now - 5*86400; resolution = '15'; break;
    case 2: from = now - 30*86400; resolution = '60'; break;
    case 3: from = now - 90*86400; resolution = 'D'; break;
    default: from = now - 5*86400; resolution = '15';
  }
  apiGet('/stock/candle', { symbol: sym, resolution: resolution, from: from, to: now },
    function(err, data) {
      if (err || !data || data.s === 'no_data' || !data.c) {
        if (callback) callback('No data', null); return;
      }
      var closes = data.c, sampled = [], max = 48;
      if (closes.length <= max) {
        for (var i = 0; i < closes.length; i++) sampled.push(Math.round(closes[i]*100));
      } else {
        var step = closes.length / max;
        for (var i = 0; i < max; i++) sampled.push(Math.round(closes[Math.floor(i*step)]*100));
      }
      if (callback) callback(null, { range: range, points: sampled });
    });
}

function preloadCompanyNames() {
  var count = settings.getSymbolCount();
  for (var i = 0; i < count; i++) {
    (function(idx) {
      var sym = settings.getSymbolName(idx);
      if (sym && !_companyCache[sym])
        setTimeout(function() { fetchCompanyName(sym, function(){}); }, idx * 300);
    })(i);
  }
}

module.exports = {
  fetchQuote: fetchQuote, fetchQuoteWithCompany: fetchQuoteWithCompany,
  fetchCandles: fetchCandles, fetchNews: fetchNews,
  fetchMarketNews: fetchMarketNews,
  fetchCompanyName: fetchCompanyName, preloadCompanyNames: preloadCompanyNames
};
