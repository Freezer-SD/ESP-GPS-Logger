var $=function(i){return document.getElementById(i)},P=location.pathname;
// Day/night: automatic (follows the device), light or dark; remembered.
var TI={auto:'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zm0 2v14a7 7 0 0 1 0-14z',light:'M12 7a5 5 0 1 0 0 10 5 5 0 0 0 0-10zM11 1h2v3h-2zm0 19h2v3h-2zM1 11h3v2H1zm19 0h3v2h-3zM4.2 2.8l2.1 2.1-1.4 1.4-2.1-2.1zm13.4 13.4 2.1 2.1-1.4 1.4-2.1-2.1zM2.8 19.8l2.1-2.1 1.4 1.4-2.1 2.1zM16.2 6.3l2.1-2.1 1.4 1.4-2.1 2.1z',dark:'M14 2a10 10 0 1 0 8 15.9A8 8 0 0 1 14 2z'};
function themeShow(){var t=document.documentElement.dataset.theme||'auto';$('theme-i').setAttribute('d',TI[t]);$('theme').title='Theme: '+(t=='auto'?'automatic (device)':t)+' - click to change'}
$('theme').onclick=function(){var o=['auto','light','dark'],t=document.documentElement.dataset.theme||'auto';t=o[(o.indexOf(t)+1)%3];
if(t=='auto'){delete document.documentElement.dataset.theme;try{localStorage.removeItem('theme')}catch(e){}}else{document.documentElement.dataset.theme=t;try{localStorage.setItem('theme',t)}catch(e){}}themeShow()};themeShow();
document.querySelectorAll('nav a').forEach(function(a){if(a.getAttribute('href')==P)a.classList.add('on')});
(function(){var n=document.querySelector('nav .container'),k='navx',x=null;try{x=sessionStorage.getItem(k)}catch(e){}
if(x!==null)n.scrollLeft=+x;else{var a=n.querySelector('.on');if(a&&a.offsetLeft+a.offsetWidth>n.clientWidth)n.scrollLeft=a.offsetLeft-16}
n.addEventListener('scroll',function(){try{sessionStorage.setItem(k,n.scrollLeft)}catch(e){}})})();
function chip(id,txt,dim,tip){var c=$(id),i=c.querySelector('svg');c.lastChild.textContent=txt;c.title=tip||'';if(i)i.classList.toggle('off',!!dim)}
var S=null,M={sd:'h',bat:'pct'};
try{M.sd=localStorage.getItem('m-sd')||'h';M.bat=localStorage.getItem('m-bat')||'pct'}catch(e){}
function mb(kb){var m=kb/1024;return m>=1024?(m/1024).toFixed(1)+' GB':Math.round(m)+' MB'}
function showSd(){var s=S;if(!s)return;if(!s.sd)return chip('c-sd','no SD',1);
var h=s.storeH+' h',f=mb(s.freeKB);chip('c-sd',M.sd=='mb'?f:h,0,(M.sd=='mb'?h+' logtime':f+' free')+' \u00b7 click to switch')}
function showBat(){var s=S;if(!s)return;var p=s.batPct+' %',v=s.bat.toFixed(2)+' V';chip('c-bat',M.bat=='v'?v:p,0,(M.bat=='v'?p:v)+' \u00b7 click to switch')}
function flip(k,a,b,f){M[k]=M[k]==a?b:a;try{localStorage.setItem('m-'+k,M[k])}catch(e){}f()}
window.addEventListener('DOMContentLoaded',function(){$('c-sd').onclick=function(){flip('sd','h','mb',showSd)};$('c-bat').onclick=function(){flip('bat','pct','v',showBat)}});
function status(){if(busy)return;fetch('/status.json').then(function(r){return r.json()}).then(function(s){S=s;
$('dev').textContent=s.name||'ESP-GPS-Logger';$('fw').textContent=s.fw+' \u00b7 '+s.display+' \u00b7 '+s.unit;
chip('c-time',s.time||'--:--',0,s.date);
var g=$('c-sig');if(s.wifi){g.querySelector('use').setAttribute('href','#i-wifi');chip('c-sig',s.wifi.ap?'AP':s.wifi.rssi+' dBm',0,s.wifi.ssid+' \u00b7 '+s.wifi.ip)}
else{chip('c-sig',s.gps.chip?s.gps.chip+' '+s.gps.sats:'no GPS',!s.gps.sats)}
showSd();
showBat();var h=13*Math.max(0,Math.min(100,s.batPct))/100;$('batfill').setAttribute('height',h.toFixed(1));$('batfill').setAttribute('y',(19.5-h).toFixed(1));
if(wxOn&&!wxDone&&!(s.wifi&&s.wifi.ap)){wxDone=true;wxStart()}}).catch(function(){})}
function wxStart(){if(S&&S.pos)return wx(S.pos.lat,S.pos.lon,'GPS');
fetch('https://get.geojs.io/v1/ip/geo.json').then(function(r){return r.json()}).then(function(g){wx(g.latitude,g.longitude,g.city||'')}).catch(function(){})}
var SKY={0:'\u2600\ufe0f',1:'\ud83c\udf24\ufe0f',2:'\u26c5',3:'\u2601\ufe0f',45:'\ud83c\udf2b\ufe0f',48:'\ud83c\udf2b\ufe0f',51:'\ud83c\udf26\ufe0f',53:'\ud83c\udf26\ufe0f',55:'\ud83c\udf26\ufe0f',61:'\ud83c\udf27\ufe0f',63:'\ud83c\udf27\ufe0f',65:'\ud83c\udf27\ufe0f',71:'\ud83c\udf28\ufe0f',73:'\ud83c\udf28\ufe0f',75:'\ud83c\udf28\ufe0f',80:'\ud83c\udf26\ufe0f',81:'\ud83c\udf27\ufe0f',82:'\ud83c\udf27\ufe0f',95:'\u26c8\ufe0f',96:'\u26c8\ufe0f',99:'\u26c8\ufe0f'};
function bft(k){var b=[1,4,7,11,17,22,28,34,41,48,56,64];for(var i=0;i<b.length;i++)if(k<b[i])return i;return 12}
function wx(lat,lon,place){fetch('https://api.open-meteo.com/v1/forecast?latitude='+lat+'&longitude='+lon+'&current=temperature_2m,cloud_cover,weather_code,wind_speed_10m,wind_gusts_10m,wind_direction_10m&wind_speed_unit=kn&timezone=auto')
.then(function(r){return r.json()}).then(function(j){var c=j.current;if(!c)return;
$('wx-sky').textContent=SKY[c.weather_code]||'';$('wx-sky').title=c.cloud_cover+'% clouds';
$('wx-temp').textContent=Math.round(c.temperature_2m)+'\u00b0C';
$('wx-wind').textContent=Math.round(c.wind_speed_10m)+' kn';
$('wx-more').textContent='gusts '+Math.round(c.wind_gusts_10m)+' \u00b7 '+bft(c.wind_speed_10m)+' Bft \u00b7 '+['N','NE','E','SE','S','SW','W','NW'][Math.round(c.wind_direction_10m/45)%8]+' \u00b7 '+c.cloud_cover+'% \u2601'+(place?' \u00b7 '+place:'');
$('wx-arrow').style.transform='rotate('+(c.wind_direction_10m+180)+'deg)';$('wx').classList.remove('hide');document.body.classList.add('wxon');fmPos()}).catch(function(){})}
// Weather bar: off by default; switching it on asks first, because the browser then
// sends the IP address and a position to open-meteo.com (and geojs.io). Remembered per browser.
var wxOn=false,wxDone=false;try{wxOn=localStorage.getItem('wx')=='1'}catch(e){}
function wxShow(){$('wxbtn').classList.toggle('on',wxOn);$('wxbtn').title='Weather: '+(wxOn?'on':'off')+' - click to change'}
function wxOff(){$('wx').classList.add('hide');document.body.classList.remove('wxon');fmPos()}
$('wxbtn').onclick=function(){
if(wxOn){wxOn=false;wxDone=false;try{localStorage.setItem('wx','0')}catch(e){}wxOff()}
else{if(!confirm('Show the weather?\n\nYour browser then sends your IP address and a position (the position of the logger if it has a GPS fix, otherwise an approximate position from your IP address) to open-meteo.com and geojs.io. The logger itself sends nothing.'))return;
wxOn=true;try{localStorage.setItem('wx','1')}catch(e){}if(S){wxDone=true;wxStart()}}
wxShow()};wxShow();
status();setInterval(function(){if(!document.hidden)status()},15000);document.addEventListener('visibilitychange',function(){if(!document.hidden)status()});
function confirmdelete() {
    return !0 == confirm("Want to delete?");
}
// File table sorting (issue #13) : newest files first after loading, click on the column
// header "Name", "Size" or "Timestamp" to sort by it, click again to reverse the order.
// Works on every page with the file table (Files, Archive Files, Archive List), the check
// on the "Timestamp" header skips the config table.
var sortCol = 2, sortDesc = true;
window.addEventListener('DOMContentLoaded', function () {
  var table = document.getElementById("esplogger");
  if (!table) return;
  var ths = table.getElementsByTagName("TH");
  if (ths.length < 3 || ths[2].textContent.indexOf("Timestamp") < 0) return;
  for (let c = 0; c < 3; c++) {
    ths[c].setAttribute("data-label", ths[c].textContent);
    ths[c].style.cursor = "pointer";
    ths[c].title = "Click to sort";
    ths[c].addEventListener("click", function () {
      sortDesc = (sortCol == c) ? !sortDesc : (c != 0);  //new column : name A-Z, size/date largest first
      sortCol = c;
      sortTable();
    });
  }
  sortTable();
});
function sortTable() {
  var table = document.getElementById("esplogger");
  var rows = Array.prototype.filter.call(table.rows, function (r) {
    return r.cells.length > sortCol && r.cells[0].tagName == "TD";  //only data rows, not the header
  });
  if (!rows.length) return;
  var body = rows[0].parentNode;
  function key(r) {
    var t = r.cells[sortCol].textContent.trim();
    return (sortCol == 1) ? (parseFloat(t) || 0) : t.toLowerCase();  //size "1.234 MB" -> number
  }
  rows.sort(function (a, b) {
    var x = key(a), y = key(b);
    return (x < y ? -1 : (x > y ? 1 : 0)) * (sortDesc ? -1 : 1);
  });
  rows.forEach(function (r) { body.appendChild(r); });  //moves the rows, header row stays on top
  var ths = table.getElementsByTagName("TH");
  for (var c = 0; c < 3; c++) {
    ths[c].textContent = ths[c].getAttribute("data-label") + (c == sortCol ? (sortDesc ? " ▼" : " ▲") : "");
  }
}
// Progress panel for downloads (the logger is busy while it sends a file).
var busy=false;
function prog(t,p,all){var g=$('prog');g.classList.toggle('hide',t===null);if(t===null)return;$('prog-t').textContent=t;
$('prog-b').style.width=(p<0?100:p)+'%';$('prog-b').classList.toggle('run',p<0);$('prog-a').style.width=all+'%'}
function download(l){var i=0,ok=0;busy=true;(function next(){if(i>=l.length){busy=false;prog(l.length>1?ok+' of '+l.length+' files downloaded':'Downloaded',100,100);setTimeout(function(){prog(null)},2500);return}
var p=l[i],n=p.replace(/^.*\//,''),q=new XMLHttpRequest(),k=i++;q.open('GET','/dl?f='+encodeURIComponent(p));q.responseType='blob';
var lab=(l.length>1?(k+1)+'/'+l.length+' ':'')+n;prog(lab+' ...',-1,k/l.length*100);
q.onprogress=function(e){if(e.lengthComputable){var f=e.loaded/e.total;prog(lab+' '+Math.round(f*100)+'% ('+(e.total/1048576).toFixed(1)+' MB)',f*100,(k+f)/l.length*100)}};
q.onload=function(){if(q.status==200){ok++;var a=document.createElement('a'),u=URL.createObjectURL(q.response);a.href=u;a.download=n;document.body.appendChild(a);a.click();a.remove();setTimeout(function(){URL.revokeObjectURL(u)},10000)}next()};
q.onerror=function(){next()};q.send()})()}
function selected(){return Array.prototype.filter.call(document.querySelectorAll('.sel'),function(c){return c.checked})}
// The action bar sits just above the weather bar (when that is shown).
function fmPos(){var b=$('actbar'),w=$('wx');if(b)b.style.bottom=(w&&!w.classList.contains('hide')?w.getBoundingClientRect().height:0)+'px'}
if(window.ResizeObserver)new ResizeObserver(fmPos).observe($('wx'));  // the weather bar changes height (wrapping, fonts)
function fmUpdate(){var b=$('actbar');if(!b)return;var l=selected().map(function(c){return c.value}),n=l.length;fmPos();
$('selcount').textContent=n?n+(innerWidth<520?'':' selected'):'';b.querySelectorAll('button').forEach(function(x){x.disabled=!n||(x.dataset.act=='rename'&&n!=1)})}
function fmRun(act){var l=selected().map(function(c){return c.value});if(!l.length)return;
if(act=='download')return download(l);
if(act=='delete'){var cf=l.some(function(f){return /(^|\/)config(_backup)?\.txt$/.test(f)});
if(!confirm(cf?'Delete '+l.length+' file(s), including a config file?\n\nWithout config.txt the logger starts with default settings (no Wi-Fi name and password). You can set it up again on the Configuration page or upload a config.txt.':'Delete '+l.length+' file(s)?'))return}
var extra={};if(act=='rename'){var o=l[0].replace(/^.*\//,''),nn=prompt('New name for '+o,o);if(!nn||nn==o)return;nn=nn.trim();
if(!/\.[A-Za-z0-9]+$/.test(nn))nn+=o.replace(/^[^.]*/,'');if(/[\/\\]/.test(nn))return alert('No / or \\ in the name');extra.to=nn}
fetch('/fileop',{method:'POST',body:new URLSearchParams(Object.assign({act:act,files:l.join('\n')},extra))}).then(function(r){return r.json()}).then(function(j){
if(j.skipped)alert(act=='rename'?'Rename failed (name in use or not allowed)':j.done+' done, '+j.skipped+' skipped');location.reload()}).catch(function(){alert('No answer from the logger')})}
window.addEventListener('DOMContentLoaded',function(){var t=$('esplogger');if(!t||!t.classList.contains('filelist'))return;
document.querySelectorAll('.sel').forEach(function(c){c.addEventListener('change',fmUpdate)});
$('selall').addEventListener('change',function(){var on=this.checked;document.querySelectorAll('.sel').forEach(function(c){c.checked=on&&c.closest('tr').style.display!='none'});fmUpdate()});
$('actbar').addEventListener('click',function(e){var a=e.target.getAttribute('data-act');if(a)fmRun(a)});fmUpdate();addEventListener('resize',fmPos);fmTools()});
function ext(v){var m=v.toLowerCase().match(/[$!]?\.([a-z0-9]+)$/);return m?m[1]:'other'}
function fmFilter(){var f=[];try{f=JSON.parse(localStorage.getItem('ext'))||[]}catch(e){}
document.querySelectorAll('.sel').forEach(function(c){var show=!f.length||f.indexOf(ext(c.value))>=0;c.closest('tr').style.display=show?'':'none';if(!show)c.checked=false});
$('fbtn').classList.toggle('on',f.length>0);$('fbtn').title=f.length?'Showing: .'+f.join(', .'):'Filter on file type';fmUpdate()}
function fmTools(){var h=document.querySelector('.fhead');if(!h||$('fbtn'))return;
var exts={};document.querySelectorAll('.sel').forEach(function(c){exts[ext(c.value)]=1});
var b=document.createElement('button');b.type='button';b.id='fbtn';b.className='nerd';b.innerHTML='<svg viewBox="0 0 24 24"><path d="M3 4h18l-7 8v6l-4 2v-8z"/></svg>';
h.querySelector('h3').nextSibling.after(b);
var o=document.createElement('select');o.id='sortsel';o.title='Sort';
[['2d','Newest first'],['2a','Oldest first'],['0a','Name A-Z'],['0d','Name Z-A'],['1d','Largest first'],['1a','Smallest first']].forEach(function(x){var e=document.createElement('option');e.value=x[0];e.textContent=x[1];o.appendChild(e)});
o.onchange=function(){sortCol=+o.value[0];sortDesc=o.value[1]=='d';sortTable()};b.after(o);
var d=$('fdlg');d.querySelector('.fl').innerHTML='';Object.keys(exts).sort().forEach(function(x){var l=document.createElement('label');l.innerHTML='<input type="checkbox" value="'+x+'"> .'+x;d.querySelector('.fl').appendChild(l)});
b.onclick=function(){var f=[];try{f=JSON.parse(localStorage.getItem('ext'))||[]}catch(e){}d.querySelectorAll('input').forEach(function(i){i.checked=f.indexOf(i.value)>=0});d.showModal()};
d.querySelector('[data-f=ok]').onclick=function(){var f=[];d.querySelectorAll('input:checked').forEach(function(i){f.push(i.value)});try{localStorage.setItem('ext',JSON.stringify(f))}catch(e){}d.close();fmFilter()};
d.querySelector('[data-f=all]').onclick=function(){try{localStorage.removeItem('ext')}catch(e){}d.close();fmFilter()};
d.addEventListener('click',function(e){if(e.target==d)d.close()});fmFilter()}
