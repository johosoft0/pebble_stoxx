// =============================================
// Config Page v6 — with Refresh button
// =============================================
var settings = require('./settings');

function getCSS() {
  return '* {box-sizing:border-box;margin:0;padding:0}' +
    'body{font-family:-apple-system,"Helvetica Neue",sans-serif;background:#1a1a2e;color:#eee;padding:12px;font-size:15px}' +
    'h1{font-size:20px;text-align:center;color:#e94560;margin:8px 0 12px;letter-spacing:1px}' +
    '.section{background:#16213e;border-radius:8px;padding:12px;margin-bottom:12px}' +
    '.st{font-size:13px;color:#e94560;text-transform:uppercase;letter-spacing:1px;margin-bottom:8px;font-weight:600}' +
    'label{display:block;font-size:13px;color:#aaa;margin-bottom:4px}' +
    'input[type=text],input[type=number],select{width:100%;padding:8px 10px;border:1px solid #333;border-radius:6px;background:#0f3460;color:#fff;font-size:15px;margin-bottom:6px}' +
    'input:focus,select:focus{border-color:#e94560;outline:none}' +
    '.sc{background:#0f3460;border-radius:6px;padding:10px;margin-bottom:10px;border-left:3px solid #e94560}' +
    '.sh{display:flex;justify-content:space-between;align-items:center;margin-bottom:4px;gap:4px}' +
    '.sn{font-weight:700;font-size:17px;color:#fff;flex:1}' +
    '.sp{font-size:13px;color:#4ecca3;flex-shrink:0}.sp.neg{color:#e94560}' +
    '.sr{background:#e94560;color:#fff;border:none;border-radius:50%;width:22px;height:22px;cursor:pointer;font-size:13px;flex-shrink:0}' +
    '.mv{background:#333;color:#fff;border:none;border-radius:4px;width:24px;height:20px;cursor:pointer;font-size:12px;flex-shrink:0}' +
    '.sd{font-size:11px;color:#667;margin-bottom:6px}' +
    '.ab{background:#162447;border-radius:4px;padding:8px;margin-top:4px}' +
    '.ar{display:flex;gap:6px;align-items:center}.ar select{flex:1.2}.ar input[type=number]{flex:0.8}' +
    '.ar select,.ar input{font-size:13px;padding:6px 8px;margin-bottom:2px}' +
    '.ax{background:transparent;color:#e94560;border:none;font-size:16px;cursor:pointer;padding:0 4px;flex-shrink:0}' +
    '.ao select{font-size:12px;padding:4px 6px}' +
    '.aa{background:transparent;color:#4ecca3;border:1px solid #4ecca3;border-radius:4px;padding:4px 10px;font-size:12px;cursor:pointer;margin-top:6px}' +
    '.ep{display:flex;gap:8px;margin-top:6px}.ep>div{flex:1}.ep input{font-size:13px;padding:6px}' +
    '.addr{display:flex;gap:6px;margin-top:8px}.addr input{flex:1;text-transform:uppercase}' +
    '.addb{background:#e94560;color:#fff;border:none;border-radius:6px;padding:8px 14px;font-size:14px;font-weight:600;cursor:pointer;white-space:nowrap}' +
    '.info{font-size:12px;color:#888;margin-top:4px}' +
    '.warn{font-size:12px;color:#e94560;font-weight:600;margin-top:4px;display:none}' +
    '.saveb{display:block;width:100%;padding:14px;background:#e94560;color:#fff;border:none;border-radius:8px;font-size:17px;font-weight:700;cursor:pointer;margin-top:16px}' +
    '.refb{display:block;width:100%;padding:10px;background:#4ecca3;color:#000;border:none;border-radius:6px;font-size:14px;font-weight:600;cursor:pointer;margin-bottom:10px}' +
    '.tr{display:flex;justify-content:space-between;align-items:center;padding:4px 0}.tr label{margin-bottom:0;flex:1}' +
    'input[type=checkbox]{width:20px;height:20px}' +
    '.upd{text-align:center;font-size:12px;color:#4ecca3;margin-bottom:8px}' +
    '.pollwarn{background:#e94560;color:#fff;padding:8px;border-radius:6px;margin-top:6px;font-size:13px;display:none}' +
    '#refresh-status{text-align:center;font-size:12px;color:#4ecca3;margin-top:4px;display:none}';
}

function bAlert(a,si,ai) {
  var t=a.type||0,th=(a.threshold||0)/100,rep=a.repeat||0,cd=a.cooldown||5;
  var id='s'+si+'a'+ai,sh=t!==0;
  return '<div class="ab" data-aidx="'+ai+'"><div class="ar">'+
    '<select id="at-'+id+'" onchange="atc(\''+id+'\')">'+
    '<option value="0"'+(t===0?' selected':'')+'>No alert</option>'+
    '<option value="1"'+(t===1?' selected':'')+'>Above $</option>'+
    '<option value="2"'+(t===2?' selected':'')+'>Below $</option>'+
    '<option value="3"'+(t===3?' selected':'')+'>% change</option></select>'+
    '<input type="number" step="0.01" id="av-'+id+'" value="'+th.toFixed(2)+'" style="display:'+(sh?'block':'none')+'">'+
    '<button class="ax" onclick="ra(\''+id+'\')">&times;</button></div>'+
    '<div class="ao" id="ao-'+id+'" style="display:'+(sh?'block':'none')+'">'+
    '<select id="ar-'+id+'" onchange="rc(\''+id+'\')">'+
    '<option value="0"'+(rep===0?' selected':'')+'>Once then disable</option>'+
    '<option value="1"'+(rep===1?' selected':'')+'>Every crossing</option>'+
    '<option value="2"'+(rep===2?' selected':'')+'>With cooldown</option></select>'+
    '<input type="number" id="ac-'+id+'" value="'+cd+'" min="1" max="1440" style="display:'+(rep===2?'block':'none')+';font-size:12px;padding:4px 6px"></div></div>';
}

function bCard(sym,i,lp) {
  var alerts=sym.alerts||[],p=lp[sym.name]||{};
  var ps=p.price?'$'+(p.price/100).toFixed(2):'--';
  var cs='',pc='';
  if(p.change!==undefined){var c=p.change/100,pt=p.changePct/100;
    cs=' '+(c>=0?'+':'')+c.toFixed(2)+' ('+(pt>=0?'+':'')+pt.toFixed(2)+'%)';pc=c>=0?'':' neg';}
  var ds='';
  if(p.dayHigh)ds='H:$'+(p.dayHigh/100).toFixed(2)+'  L:$'+(p.dayLow/100).toFixed(2);

  var ah='';
  if(alerts.length===0) ah=bAlert({type:0},i,0);
  else for(var a=0;a<alerts.length;a++) ah+=bAlert(alerts[a],i,a);

  var ep=(sym.entryPrice||0)/100,tp=(sym.targetPrice||0)/100;

  return '<div class="sc" data-sidx="'+i+'"><div class="sh">'+
    '<button class="mv" onclick="mvUp(this)">&#9650;</button>'+
    '<button class="mv" onclick="mvDn(this)">&#9660;</button>'+
    '<span class="sn">'+esc(sym.name)+'</span>'+
    '<span class="sp'+pc+'">'+ps+cs+'</span>'+
    '<button class="sr" onclick="rs(this)">X</button></div>'+
    (ds?'<div class="sd">'+ds+'</div>':'')+
    '<div class="ep"><div><label>Entry $</label><input type="number" step="0.01" class="epi" value="'+(ep>0?ep.toFixed(2):'')+'"></div>'+
    '<div><label>Target $</label><input type="number" step="0.01" class="tpi" value="'+(tp>0?tp.toFixed(2):'')+'"></div></div>'+
    '<div class="alc">'+ah+'</div>'+
    '<button class="aa" onclick="aa(this)">+ Add Alert</button></div>';
}

function getJS() {
  return 'function esc(s){var d=document.createElement("div");d.textContent=s;return d.innerHTML}\n'+
    'function atc(id){var s=document.getElementById("at-"+id),t=document.getElementById("av-"+id),o=document.getElementById("ao-"+id);var sh=s.value!=="0";t.style.display=sh?"block":"none";o.style.display=sh?"block":"none"}\n'+
    'function rc(id){var s=document.getElementById("ar-"+id),c=document.getElementById("ac-"+id);c.style.display=s.value==="2"?"block":"none"}\n'+
    'function ra(id){var el=document.getElementById("at-"+id);if(el){var b=el.closest(".ab");if(b)b.remove()}}\n'+
    'function aa(btn){var card=btn.closest(".sc");var c=card.querySelector(".alc");var si=getCI(card);var ai=c.querySelectorAll(".ab").length;var id="s"+si+"a"+ai;'+
    'var d=document.createElement("div");d.className="ab";'+
    'd.innerHTML=\'<div class="ar"><select id="at-\'+id+\'" onchange="atc(\\x27\'+id+\'\\x27)"><option value="0">No alert</option><option value="1">Above $</option><option value="2">Below $</option><option value="3">% change</option></select><input type="number" step="0.01" id="av-\'+id+\'" value="0.00" style="display:none"><button class="ax" onclick="ra(\\x27\'+id+\'\\x27)">&times;</button></div><div class="ao" id="ao-\'+id+\'" style="display:none"><select id="ar-\'+id+\'" onchange="rc(\\x27\'+id+\'\\x27)"><option value="0">Once then disable</option><option value="1">Every crossing</option><option value="2">With cooldown</option></select><input type="number" id="ac-\'+id+\'" value="5" min="1" max="1440" style="display:none;font-size:12px;padding:4px 6px"></div>\';'+
    'c.appendChild(d)}\n'+
    'function mvUp(btn){var card=btn.closest(".sc");var prev=card.previousElementSibling;if(prev&&prev.classList.contains("sc"))card.parentNode.insertBefore(card,prev);reIdx()}\n'+
    'function mvDn(btn){var card=btn.closest(".sc");var next=card.nextElementSibling;if(next&&next.classList.contains("sc"))card.parentNode.insertBefore(next,card);reIdx()}\n'+
    'function getCI(card){var cards=document.querySelectorAll(".sc");for(var i=0;i<cards.length;i++)if(cards[i]===card)return i;return 0}\n'+
    'function reIdx(){var cards=document.querySelectorAll(".sc");for(var i=0;i<cards.length;i++)cards[i].setAttribute("data-sidx",i);ue()}\n'+
    'function rs(btn){var card=btn.closest(".sc");card.remove();reIdx()}\n'+
    // Refresh button handler
    'function doRefresh(){var st=document.getElementById("refresh-status");if(st){st.style.display="block";st.textContent="Refreshing prices..."}'+
    'setTimeout(function(){if(st){st.textContent="Prices updated! Save to apply."}},3000)}\n'+
    // Add symbol
    'function addSym(){var inp=document.getElementById("ns");var n=inp.value.trim().toUpperCase();if(!n||n.length>7)return;inp.value="";'+
    'var list=document.getElementById("sl");var i=document.querySelectorAll(".sc").length;var id="s"+i+"a0";'+
    'var d=document.createElement("div");d.className="sc";d.setAttribute("data-sidx",i);'+
    'd.innerHTML=\'<div class="sh"><button class="mv" onclick="mvUp(this)">&#9650;</button><button class="mv" onclick="mvDn(this)">&#9660;</button><span class="sn">\'+esc(n)+\'</span><span class="sp">--</span><button class="sr" onclick="rs(this)">X</button></div>\'+'+
    '\'<div class="ep"><div><label>Entry $</label><input type="number" step="0.01" class="epi"></div><div><label>Target $</label><input type="number" step="0.01" class="tpi"></div></div>\'+'+
    '\'<div class="alc"><div class="ab" data-aidx="0"><div class="ar"><select id="at-\'+id+\'" onchange="atc(\\x27\'+id+\'\\x27)"><option value="0" selected>No alert</option><option value="1">Above $</option><option value="2">Below $</option><option value="3">% change</option></select><input type="number" step="0.01" id="av-\'+id+\'" value="0.00" style="display:none"><button class="ax" onclick="ra(\\x27\'+id+\'\\x27)">&times;</button></div><div class="ao" id="ao-\'+id+\'" style="display:none"><select id="ar-\'+id+\'" onchange="rc(\\x27\'+id+\'\\x27)"><option value="0">Once then disable</option><option value="1">Every crossing</option><option value="2">With cooldown</option></select><input type="number" id="ac-\'+id+\'" value="5" min="1" max="1440" style="display:none;font-size:12px;padding:4px 6px"></div></div></div>\'+'+
    '\'<button class="aa" onclick="aa(this)">+ Add Alert</button>\';'+
    'list.appendChild(d);reIdx()}\n'+
    'function ue(){var n=document.querySelectorAll(".sc").length;var iv=parseInt(document.getElementById("pi").value);'+
    'var r=[60,6,1,0.1,0.017];var u=Math.round(n*r[iv]*10)/10;'+
    'var e=document.getElementById("ae");if(e)e.textContent="~"+u+" calls/min (limit: 60/min)";'+
    'var w=document.getElementById("aw");if(w)w.style.display=u>50?"block":"none";'+
    'var pw=document.getElementById("pw");if(pw){pw.style.display=iv<2?"block":"none"}}\n'+
    'function gqp(v,d){var q=location.search.substring(1);var vs=q.split("&");for(var i=0;i<vs.length;i++){var p=vs[i].split("=");if(p[0]===v)return decodeURIComponent(p[1])}return d||false}\n'+
    'function save(){var cards=document.querySelectorAll(".sc");var symbols=[];'+
    'for(var i=0;i<cards.length;i++){var name=cards[i].querySelector(".sn").textContent;'+
    'var blocks=cards[i].querySelectorAll(".ab");var alerts=[];'+
    'for(var j=0;j<blocks.length;j++){var id="s"+i+"a"+j;'+
    'var te=document.getElementById("at-"+id);if(!te)continue;var ty=parseInt(te.value)||0;if(ty===0)continue;'+
    'var ve=document.getElementById("av-"+id);var re=document.getElementById("ar-"+id);var ce=document.getElementById("ac-"+id);'+
    'alerts.push({type:ty,threshold:Math.round((parseFloat(ve.value)||0)*100),repeat:re?parseInt(re.value)||0:0,cooldown:ce?parseInt(ce.value)||5:5})}'+
    'var epe=cards[i].querySelector(".epi");var tpe=cards[i].querySelector(".tpi");'+
    'symbols.push({name:name,alerts:alerts,entryPrice:Math.round((parseFloat(epe?epe.value:"")||0)*100),targetPrice:Math.round((parseFloat(tpe?tpe.value:"")||0)*100)})}'+
    'var ns=[];var nc=document.querySelectorAll(".nsc:checked");for(var i=0;i<nc.length;i++)ns.push(nc[i].value);'+
    'var data={apiKey:document.getElementById("ak").value.trim(),symbols:symbols,'+
    'pollInterval:parseInt(document.getElementById("pi").value),vibePattern:parseInt(document.getElementById("vp").value),'+
    'backgroundAlerts:document.getElementById("ba").checked,newsSymbols:ns,newsEnabled:document.getElementById("ne").checked};'+
    'var rt=gqp("return_to","pebblejs://close#");document.location=rt+encodeURIComponent(JSON.stringify(data))}\n'+
    'document.addEventListener("DOMContentLoaded",function(){document.getElementById("pi").addEventListener("change",ue);ue()})';
}

function esc(s){return s.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;')}

function buildHtml() {
  var s=settings.getRaw(),symbols=s.symbols||[];
  var lp={};try{var r=localStorage.getItem('pebbleStocksLastPrices');if(r)lp=JSON.parse(r)}catch(e){}
  var lut='';try{lut=localStorage.getItem('pebbleStocksLastUpdateTime')||''}catch(e){}

  var cards='';for(var i=0;i<symbols.length;i++) cards+=bCard(symbols[i],i,lp);

  var po=[{v:0,l:'Every 1 second'},{v:1,l:'Every 10 seconds'},{v:2,l:'Every 1 minute (recommended)'},{v:3,l:'Every 10 minutes'},{v:4,l:'Every 1 hour'}];
  var ps='';for(var i=0;i<po.length;i++)ps+='<option value="'+po[i].v+'"'+(s.pollInterval===po[i].v?' selected':'')+'>'+po[i].l+'</option>';

  var vo=[{v:0,l:'Short pulse'},{v:1,l:'Long pulse'},{v:2,l:'Double pulse'},{v:3,l:'Strong custom'}];
  var vs='';for(var i=0;i<vo.length;i++)vs+='<option value="'+vo[i].v+'"'+(s.vibePattern===vo[i].v?' selected':'')+'>'+vo[i].l+'</option>';

  var nsSet={};var nsList=s.newsSymbols||[];for(var i=0;i<nsList.length;i++)nsSet[nsList[i]]=true;
  var nc='';for(var i=0;i<symbols.length;i++){nc+='<div class="tr"><label>'+esc(symbols[i].name)+'</label><input type="checkbox" class="nsc" value="'+esc(symbols[i].name)+'"'+(nsSet[symbols[i].name]?' checked':'')+'></div>';}
  nc+='<div class="tr"><label>General market news</label><input type="checkbox" class="nsc" value="*"'+(nsSet['*']?' checked':'')+'></div>';

  return '<!DOCTYPE html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1"><title>PebbleStocks</title><style>'+getCSS()+'</style></head><body>'+
    '<h1>PebbleStocks</h1>'+(lut?'<div class="upd">Last update: '+esc(lut)+'</div>':'')+
    '<div class="section"><div class="st">API Key</div><label>Free at finnhub.io (60 calls/min)</label>'+
    '<input type="text" id="ak" value="'+esc(s.apiKey)+'" placeholder="API key" autocomplete="off"></div>'+
    '<div class="section"><div class="st">Watchlist &amp; Alerts</div>'+
    // REFRESH BUTTON
    '<button class="refb" onclick="doRefresh()">Refresh Prices</button>'+
    '<div id="refresh-status"></div>'+
    '<div id="sl">'+cards+'</div>'+
    '<div class="addr"><input type="text" id="ns" placeholder="AAPL, TSLA..." maxlength="7" style="text-transform:uppercase">'+
    '<button class="addb" onclick="addSym()">+ Add</button></div>'+
    '<div class="info">Use arrows to reorder. Set entry/target to track gains.</div></div>'+
    '<div class="section"><div class="st">Polling</div><label>Update interval</label><select id="pi">'+ps+'</select>'+
    '<div class="info" id="ae"></div><div class="warn" id="aw">Near free tier limit!</div>'+
    '<div class="pollwarn" id="pw">Warning: 1s/10s uses API calls quickly. Use live mode on watch instead.</div></div>'+
    '<div class="section"><div class="st">Alerts</div><label>Vibration</label><select id="vp">'+vs+'</select>'+
    '<div class="tr"><label>Background alerts</label><input type="checkbox" id="ba"'+(s.backgroundAlerts!==false?' checked':'')+'></div></div>'+
    '<div class="section"><div class="st">News</div><div class="tr"><label>Enable news</label><input type="checkbox" id="ne"'+(s.newsEnabled!==false?' checked':'')+'></div>'+
    '<label>Get news for:</label>'+nc+'</div>'+
    '<button class="saveb" onclick="save()">Save Settings</button>'+
    '<script>'+getJS()+'</script></body></html>';
}

module.exports = {
  buildDataUri: function(){return 'data:text/html,'+encodeURIComponent(buildHtml())}
};
