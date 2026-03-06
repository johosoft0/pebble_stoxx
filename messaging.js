// =============================================
// Messaging Module — INTEGER KEYS
// =============================================
var settings = require('./settings');

var K = {
  Command:0, SymbolIndex:1, SymbolName:2, CompanyName:3,
  Price:4, DayOpen:5, DayHigh:6, DayLow:7, PrevClose:8,
  Change:9, ChangePercent:10, AlertTriggered:11,
  AlertSymbol:12, AlertMessage:13, AlertType:14, AlertThreshold:15,
  NewsHeadline:16, NewsSource:17, NewsSymbol:18,
  WatchlistCount:19, PollInterval:20, VibePattern:21,
  LastUpdate:22, ErrorMessage:23
};

var _queue = [];
var _sending = false;

function sendNext() {
  if (_sending || _queue.length === 0) return;
  _sending = true;
  var dict = _queue.shift();
  Pebble.sendAppMessage(dict,
    function() { _sending = false; if (_queue.length > 0) setTimeout(sendNext, 80); },
    function(e) {
      console.log('sendAppMessage FAIL');
      _sending = false;
      if (!dict._r) { dict._r = true; _queue.unshift(dict); setTimeout(sendNext, 400); }
    }
  );
}

function enqueue(dict) { _queue.push(dict); sendNext(); }

function timeStr() {
  var d = new Date(), h = d.getHours(), m = d.getMinutes();
  var ap = h >= 12 ? 'PM' : 'AM';
  h = h % 12; if (h === 0) h = 12;
  return h + ':' + (m < 10 ? '0' : '') + m + ' ' + ap;
}

function sendQuote(q) {
  var d = {};
  d[K.Command]=10; d[K.SymbolIndex]=q.index; d[K.SymbolName]=q.symbol;
  d[K.CompanyName]=(q.company||'').substring(0,22);
  d[K.Price]=q.price; d[K.DayOpen]=q.dayOpen; d[K.DayHigh]=q.dayHigh;
  d[K.DayLow]=q.dayLow; d[K.PrevClose]=q.prevClose;
  d[K.Change]=q.change; d[K.ChangePercent]=q.changePct;
  d[K.LastUpdate]=timeStr();
  enqueue(d);
}

function sendAlert(symbol, message) {
  var d = {};
  d[K.Command]=11; d[K.AlertSymbol]=symbol; d[K.AlertMessage]=message.substring(0,38);
  enqueue(d);
}

function sendNewsItem(symbol, headline, source) {
  var d = {};
  d[K.Command]=12; d[K.NewsSymbol]=symbol; d[K.NewsHeadline]=headline; d[K.NewsSource]=source;
  enqueue(d);
}

function sendChartData(range, points) {
  var str = points.join(',');
  if (str.length > 200) {
    var f = []; var step = points.length / 30;
    for (var i = 0; i < 30; i++) f.push(points[Math.floor(i * step)]);
    str = f.join(',');
  }
  var d = {};
  d[K.Command]=15; d[K.AlertType]=range; d[K.ErrorMessage]=str;
  enqueue(d);
}

function sendConfigToWatch() {
  var count = settings.getSymbolCount();
  console.log('sendConfigToWatch: ' + count + ' symbols');

  var c = {}; c[K.Command]=14; c[K.WatchlistCount]=count;
  c[K.PollInterval]=settings.getPollInterval();
  c[K.VibePattern]=settings.getVibePattern();
  enqueue(c);

  var symbols = settings.getSymbols();
  for (var i = 0; i < symbols.length; i++) {
    var pa = settings.getPrimaryAlert(i);
    var ac = settings.getAlertCount(i);
    var alerts = settings.getAlerts(i);

    // Encode alert2 as "type:threshold" in ErrorMessage
    var alert2str = '';
    if (alerts.length >= 2) {
      alert2str = alerts[1].type + ':' + alerts[1].threshold;
    }

    // Encode entry:target prices in LastUpdate field during config
    // Format: "entry|target" in cents, e.g. "15000|22000"
    var ep = settings.getEntryPrice(i);
    var tp = settings.getTargetPrice(i);
    var priceStr = ep + '|' + tp;

    var s = {}; s[K.Command]=10; s[K.SymbolIndex]=i;
    s[K.SymbolName]=symbols[i].name;
    s[K.CompanyName]='';  // will be filled by quote fetch
    s[K.Price]=0;
    s[K.AlertType]=pa.type; s[K.AlertThreshold]=pa.threshold;
    s[K.AlertTriggered]=ac;
    if (alert2str) s[K.ErrorMessage]=alert2str;
    s[K.LastUpdate]=priceStr;  // entry|target encoded here during config
    enqueue(s);
  }
}

function sendError(m) {
  var d = {}; d[K.Command]=13; d[K.ErrorMessage]=m.substring(0,58);
  enqueue(d);
}

module.exports = {
  K: K, sendQuote: sendQuote, sendAlert: sendAlert,
  sendNewsItem: sendNewsItem, sendChartData: sendChartData,
  sendConfigToWatch: sendConfigToWatch, sendError: sendError
};
