//html files readable
extern RTC_DATA_ATTR float RTC_calibration_bat;
extern char apiKey[MAX_API_KEY_LENGTH] ;
extern String apiKeyShort ; //only show first 20 chars of the api
// De configpagina toont alleen het begin van de API key, zodat de volledige
// sleutel niet op het scherm staat. Gebruikt bij boot en na het opslaan.
inline String kortApiKey(const String& key) {
  if (key.length() > 20) return key.substring(0, 20) + "...";
  return key;
}
//header file readable
#ifdef NO_WEB_SCREENS
#define SCREENS_TAB_HINT ""
#else
#define SCREENS_TAB_HINT " Easier: the <a href='/screens'>Screens</a> tab."
#endif
const char html_header[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP-GPS-Logger</title>
<link rel="icon" type="image/png" sizes="32x32" href="/favicon.png?v=@V@"><link rel="apple-touch-icon" href="/esp-gps-icon-180.png?v=@V@">
<script>try{var t=localStorage.getItem("theme");if(t)document.documentElement.dataset.theme=t}catch(e){}</script><link rel="stylesheet" href="/app.css?v=@V@"><script src="/app.js?v=@V@" defer></script>
<svg width="0" height="0" style="position:absolute"><defs>
<symbol id="i-sat" viewBox="0 0 24 24"><path d="M3 21v-4h3v4zm6 0v-9h3v9zm6 0V7h3v14z"/></symbol>
<symbol id="i-wifi" viewBox="0 0 24 24"><path d="M12 20a2 2 0 1 1 0-4 2 2 0 0 1 0 4zm-4.6-5.2-1.5-1.5a8.6 8.6 0 0 1 12.2 0l-1.5 1.5a6.5 6.5 0 0 0-9.2 0zM4.3 11.7 2.8 10.2a13 13 0 0 1 18.4 0l-1.5 1.5a10.9 10.9 0 0 0-15.4 0z"/></symbol>
<symbol id="i-sd" viewBox="0 0 24 24"><path d="M8 2h10a2 2 0 0 1 2 2v16a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2V6zm2 2v4h2V4zm3 0v4h2V4zm3 0v4h2V4z"/></symbol>
</defs></svg>
</head><body>
<header id="top"><div class="container">
<a class="brand" href="/"><span class="tile"><svg viewBox="0 0 240 240"><path fill-rule="evenodd" d="M204 222 206 222 207 220 208 222 218 222 221 216 211 216 209 219 208 216 205 216zM207 219 208 218 209 220 208 221zM211 220 213 217 217 217 218 218 216 221 212 221zM184 222 190 222 191 221 192 222 194 221 195 222 200 222 203 216 199 216 194 220 191 216 187 216zM196 220 199 218 200 219 199 221zM187 219 189 218 191 221 190 222 188 221zM178 165 171 169 167 174 165 179 165 189 167 194 170 198 174 201 179 203 189 203 195 200 200 195 203 189 203 179 201 174 198 170 194 167 189 165zM208 78 192 77 191 76 172 77 171 78 166 78 165 79 157 80 145 84 129 92 120 98 100 117 92 128 84 143 78 160 77 169 75 175 75 186 78 196 82 203 90 211 99 216 105 218 121 218 127 216 135 212 146 200 149 194 152 177 156 169 164 160 172 155 178 153 182 153 183 152 197 153 205 157 208 156 214 147 215 138 216 137 216 131 217 130 216 127 203 122 191 121 190 120 170 122 161 125 151 130 144 135 134 145 129 152 123 164 120 174 119 184 116 187 112 188 106 183 109 165 116 149 126 135 142 121 157 113 170 109 175 109 176 108 198 108 199 109 209 110 213 96 213 91zM180 42 165 33 145 37 130 42 109 52 95 61 86 68 67 87 52 108 49 115 46 119 46 121 40 133 33 157 32 167 40 180 47 188 62 188 63 168 64 167 65 158 69 145 79 124 92 106 105 93 123 80 139 72 153 67 166 65 167 64 186 63 186 48zM129 23 128 22 107 22 106 23 101 23 100 24 92 25 74 32 57 43 41 59 33 71 27 83 23 95 23 99 21 105 21 112 20 113 20 128 21 130 27 132 32 118 41 101 56 80 71 64 84 53 100 42 119 32 130 28zM42 28 28 42 21 51 13 64 5 83 5 86 2 95 2 99 1 100 1 108 0 109 0 129 1 130 1 137 2 138 4 151 8 163 19 185 34 204 46 214 67 226 69 226 83 232 86 232 90 234 94 234 99 236 103 236 104 237 119 238 120 239 239 239 239 116 238 115 238 107 237 106 237 101 236 100 236 96 235 95 233 84 227 70 227 68 220 55 210 41 193 25 174 13 160 7 151 5 147 3 143 3 137 1 129 1 128 0 108 0 107 1 100 1 99 2 87 4 64 13 51 21zM210 234 211 233 216 233 213 233 212 232 214 229 220 229 221 230 220 231 216 231 219 231 220 232 218 235 211 235zM202 234 205 229 211 229 212 230 210 233 205 233 204 235zM194 234 194 232 196 229 203 229 204 230 197 232 197 233 199 233 202 231 203 232 201 235 195 235zM172 234 173 233 177 233 174 233 173 232 174 231 178 231 174 231 173 230 174 229 181 229 182 230 181 232 182 231 186 231 183 231 182 230 183 229 188 229 189 230 188 233 184 233 188 233 189 234 188 235 181 235 180 234 179 235 173 235zM163 234 166 229 172 229 173 230 172 233 167 233 165 235zM155 234 156 233 160 233 157 233 156 232 158 229 164 229 165 230 164 231 160 231 163 231 164 232 162 235 156 235zM146 234 149 229 156 229 157 230 156 231 151 231 155 231 156 232 155 233 150 233 154 233 155 234 154 235 147 235zM53 36 71 24 88 17 100 15 101 14 107 14 108 13 129 13 130 14 136 14 137 15 149 17 169 25 187 37 202 52 209 62 216 75 221 89 221 92 224 101 224 106 225 107 225 114 226 115 226 225 225 226 119 226 118 225 105 224 104 223 100 223 79 217 64 210 53 203 39 190 27 173 18 153 18 150 16 146 15 138 14 137 14 130 13 129 13 108 14 107 14 101 15 100 17 88 25 69 36 53z"/></svg></span>
<span><b id="dev">ESP-GPS-Logger</b><small id="fw">&nbsp;</small></span></a>
<span class="gear" id="gear"><button type="button" id="wxbtn" title="Weather: off"><svg viewBox="0 0 24 24"><path d="M6.5 19a4.5 4.5 0 0 1-.4-8.98A6 6 0 0 1 17.7 9.5 4.8 4.8 0 0 1 17.5 19z"/></svg></button><button type="button" id="theme" title="Theme: automatic"><svg viewBox="0 0 24 24"><path id="theme-i" d=""/></svg></button></span>
<div class="chips">
<span class="chip" id="c-time"><span>--:--</span></span>
<span class="chip" id="c-sig"><svg><use href="#i-sat"/></svg><span>-</span></span>
<span class="chip" id="c-sd"><svg><use href="#i-sd"/></svg><span>-</span></span>
<span class="chip" id="c-bat"><svg viewBox="0 0 24 24"><path d="M9 1h6v2h2a2 2 0 0 1 2 2v16a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h2zM7 5v16h10V5z"/><rect id="batfill" x="8.5" y="19.5" width="7" height="0"/></svg><span>-</span></span>
</div>
<div id="wx" class="hide"><span id="wx-sky"></span><b id="wx-temp"></b><svg class="arrow" id="wx-arrow" viewBox="0 0 24 24"><path d="M12 2l6 18-6-4-6 4z"/></svg><b id="wx-wind"></b><small id="wx-more"></small></div>
</div></header>
<nav><div class="container">
<a href="/">Files</a>)====="
#ifndef NO_WEB_RESULTS
R"=====(<a href="/results">Results</a>)====="
#endif
#ifndef NO_WEB_SCREENS
R"=====(<a href="/screens">Screens</a>)====="
#endif
R"=====(<a href="/config">Configuration</a><a href="/firmware">Firmware</a><a href="/gpstc">GPSTC</a><a href="https://github.com/RP6conrad/ESP-GPS-Logger" target="_blank">GitHub &#8599;</a>
</div></nav>
<main class="container">
<div id="prog" class="hide"><div id="prog-t"></div><div class="pbar"><i id="prog-b"></i></div><div class="pbar all"><i id="prog-a"></i></div></div>
<dialog id="fdlg"><h4>Show file types</h4><div class="fl"></div><h4 style="margin-top:14px">Posted</h4><div class="pf"><label>SpeedSurf.app<select data-p="S"><option value="">any</option><option value="y">posted</option><option value="n">not posted</option></select></label><label>GPS-Speedsurfing<select data-p="G"><option value="">any</option><option value="y">posted</option><option value="n">not posted</option></select></label></div><div style="display:flex;gap:8px;margin-top:12px"><button data-f="ok">Show selected</button><button data-f="all" class="button_del">Show all</button></div></dialog>
<dialog id="post"><h4>Post session</h4><p class="sub">Selected .gpy files</p><button data-act="upload" id="p-ss">SpeedSurf.app</button><small id="p-ss-n"></small><form method="dialog"><button class="button_del">Cancel</button></form></dialog>
<dialog id="dup"><h4 id="dup-t"></h4><p class="sub" id="dup-x"></p><button id="dup-new"></button><button id="dup-all" class="button_off"></button><form method="dialog"><button class="button_del">Cancel</button></form></dialog>
<dialog id="tagd"><h4>Tag as posted</h4><p class="sub" id="tag-n"></p><div class="tr"><span><small class="pc pc-S"><b>S</b><i>S</i></small>SpeedSurf.app</span><button data-t="+S">Tag</button><button data-t="-S" class="button_del">Untag</button></div><div class="tr"><span><small class="pc pc-G">G</small>GPS-Speedsurfing</span><button data-t="+G">Tag</button><button data-t="-G" class="button_del">Untag</button></div><div class="tr"><span>Both</span><button data-t="+SG">Tag</button><button data-t="-SG" class="button_del">Untag</button></div><form method="dialog"><button class="button_off">Close</button></form></dialog>
<dialog id="info"><h4 id="info-t"></h4><div id="info-x" style="margin-bottom:12px"></div><form method="dialog" style="text-align:right"><button>OK</button></form></dialog>
)=====";
constexpr char app_css[] PROGMEM = R"=====(:root{color-scheme:light dark;--bg:#eef2f6;--card:#fff;--ink:#16212d;--muted:#66717e;--line:#dde3ea;--acc:#0a7cc2;--acc2:#0fa3a3;--bad:#c94848;--top:#fff;--top-ink:#16212d;--chip:#eef2f6;--wind:#0fa3a3;--r:14px}
@media(prefers-color-scheme:dark){:root:not([data-theme=light]){--bg:#0e141b;--card:#18212b;--ink:#e6edf3;--muted:#93a1b0;--line:#2a3643;--acc:#3aa7ef;--acc2:#33c2c2;--bad:#e06666;--top:linear-gradient(120deg,#0b2540,#11507c);--top-ink:#fff;--chip:#ffffff1f;--wind:#7fe0e0}}
:root[data-theme=dark]{--bg:#0e141b;--card:#18212b;--ink:#e6edf3;--muted:#93a1b0;--line:#2a3643;--acc:#3aa7ef;--acc2:#33c2c2;--bad:#e06666;--top:linear-gradient(120deg,#0b2540,#11507c);--top-ink:#fff;--chip:#ffffff1f;--wind:#7fe0e0}
:root[data-theme=light]{color-scheme:light}:root[data-theme=dark]{color-scheme:dark}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--ink);font:15px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,Arial,sans-serif;min-height:100vh}
a{color:var(--acc)}
h1,h2,h3{margin:.6em 0 .4em;line-height:1.25}h3{font-size:1.1rem}
.container{max-width:1100px;margin:0 auto;padding:0 16px}
#top{background:var(--top);color:var(--top-ink);border-bottom:1px solid var(--line)}
#top .container{display:flex;flex-wrap:wrap;align-items:center;gap:8px 14px;padding-top:8px;padding-bottom:8px}
.brand{display:flex;align-items:center;gap:10px;color:inherit;text-decoration:none;min-width:0}
.brand .tile{width:40px;height:40px;flex:none;background:#fff;border-radius:10px;padding:3px;border:1px solid var(--line)}
.brand .tile svg{width:100%;height:100%;display:block;fill:#000}
.brand b{display:block;font-size:1.05rem;letter-spacing:.2px}.brand small{display:block;opacity:.7;font-size:.78rem}
.gear{display:flex;gap:6px;margin-right:auto}
.gear img{height:30px;max-width:70px;background:#fff;border-radius:8px;padding:3px 5px;object-fit:contain;border:1px solid var(--line)}
.chips{display:flex;gap:4px}
.chip{display:flex;align-items:center;gap:4px;background:var(--chip);border-radius:999px;padding:3px 9px;font-size:.82rem;white-space:nowrap;font-variant-numeric:tabular-nums}
.chip svg{width:16px;height:16px;fill:currentColor;flex:none}
.chip .off{opacity:.35}#c-sd,#c-bat{cursor:pointer;user-select:none}
#wx{position:fixed;left:0;right:0;bottom:0;z-index:6;display:flex;align-items:center;justify-content:center;flex-wrap:wrap;gap:4px 8px;padding:7px 12px;font-size:.85rem;background:var(--top);color:var(--top-ink);border-top:1px solid var(--line);box-shadow:0 -2px 8px #0000001a}
#wx .arrow{width:18px;height:18px;fill:var(--wind);transition:transform .4s}
#wx b{font-size:.98rem}#wx small{opacity:.75}
body{padding-bottom:96px}
@media(max-width:420px){.chips{justify-content:space-between}}
@media(max-width:560px){.chips{width:100%}.gear{margin:0 0 0 auto}.gear img{height:28px}.brand{flex:1 1 120px}.brand>span:last-child{min-width:0}.brand b,.brand small{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}#theme,#wxbtn{width:36px;height:36px}#theme svg,#wxbtn svg{width:18px;height:18px}.gear{gap:4px}}
nav{background:var(--card);border-bottom:1px solid var(--line);position:sticky;top:0;z-index:5}
nav .container{display:flex;gap:4px;overflow-x:auto;scrollbar-width:none;padding-top:6px;padding-bottom:6px}
nav a{flex:none;color:var(--muted);text-decoration:none;padding:6px 10px;border-radius:999px;font-size:.92rem}
@media(max-width:520px){nav .container{gap:0;padding-left:8px;padding-right:8px;justify-content:space-between}nav a{padding:5px 6px;font-size:.78rem}nav a.on{font-size:.88rem;padding:5px 10px}}
nav a:hover{background:var(--bg);color:var(--ink)}nav a.on{background:var(--acc);color:#fff}
main{padding:14px 0 40px}
.kv{display:grid;grid-template-columns:auto 1fr;gap:2px 12px;font-size:.9rem}.kv span:nth-child(odd){color:var(--muted)}
.card{background:var(--card);border:1px solid var(--line);border-radius:var(--r);padding:14px 16px;box-shadow:0 1px 3px #0000000d}
input,select,textarea{font:inherit;color:var(--ink);background:var(--bg);border:1px solid var(--line);border-radius:8px;padding:6px 9px;max-width:100%}
input[type=checkbox],input[type=radio]{width:auto}
.button,.btn,button,input[type=submit]{background:var(--acc);color:#fff;border:0;border-radius:999px;padding:6px 16px;font:inherit;font-size:.9rem;cursor:pointer;text-decoration:none;display:inline-block;margin:2px}
.button:hover,.btn:hover,input[type=submit]:hover{filter:brightness(1.1)}
.button_del{background:transparent;color:var(--bad);border:1px solid var(--bad);border-radius:999px;padding:5px 14px;font:inherit;font-size:.9rem;cursor:pointer;margin:2px}
.button_del:hover{background:var(--bad);color:#fff}
.scroll{overflow-x:auto;border-radius:var(--r);border:1px solid var(--line);background:var(--card);margin:8px 0 16px}
#esplogger{border-collapse:collapse;width:100%;font-size:.9rem}
#esplogger td,#esplogger th{padding:8px 10px;border-bottom:1px solid var(--line);text-align:left;vertical-align:middle}
#esplogger th{background:var(--acc);color:#fff;font-weight:600;position:sticky;top:0}
@media(hover:hover){#esplogger tr:hover td{background:color-mix(in srgb,var(--acc) 7%,transparent)}}
#esplogger form{display:inline}
form.card,.fw{max-width:420px;margin:30px auto;text-align:center}
#file-input{display:block;padding:12px;border:1px dashed var(--line);border-radius:10px;margin:12px 0;cursor:pointer}
#prgbar{background:var(--bg);border-radius:10px;overflow:hidden}#bar{background:var(--acc2);width:0;height:10px}
.filelist th,.filelist td:nth-child(2),.filelist td:nth-child(3){white-space:nowrap}.filelist td:first-child{word-break:break-word}
@media(max-width:520px){.filelist tr:first-child{display:none}
.filelist tr{display:grid;grid-template-columns:1fr auto;gap:0 10px;align-items:baseline;padding:9px 10px;border-bottom:1px solid var(--line)}
.filelist td{border:0!important;padding:0!important}.filelist td:nth-child(1){grid-area:1/1/2/3;min-width:0}
.filelist label.f{flex-wrap:nowrap}.filelist .fn{flex:0 1 auto;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.filelist .bline{flex:none;padding:0}
.filelist td:nth-child(2),.filelist td:nth-child(3){color:var(--muted);font-size:.8rem}.filelist td:nth-child(2){grid-area:2/1;padding-left:26px!important}.filelist td:nth-child(2)::after{content:' MB'}.filelist td:nth-child(3){grid-area:2/2;text-align:right}}
.fhead{display:flex;align-items:center;gap:10px;margin:6px 0 4px}.fhead h3{margin:0}
.fhead .nerd{border-color:var(--line);margin:0}.fhead .nerd svg{fill:var(--muted)}.fhead .nerd.on{background:var(--acc);border-color:var(--acc)}.fhead .nerd.on svg{fill:#fff}
.selall{color:var(--muted);font-size:.9rem;cursor:pointer;display:flex;align-items:center;gap:3px;white-space:nowrap;flex:none}
label.f{display:flex;flex-wrap:wrap;align-items:center;gap:0 8px;cursor:pointer;font-weight:500}
.bline{flex:0 0 100%;padding-left:26px;line-height:1.2}.bline .badge{margin:0;display:inline-block;max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;vertical-align:top}label.f input{width:18px;height:18px;flex:none;accent-color:var(--acc)}
.badge{font-size:.72rem;background:var(--acc2);color:#fff;border-radius:6px;padding:0 6px;margin-left:4px}
#actbar{position:fixed;left:0;right:0;bottom:0;z-index:7;display:grid;grid-template-columns:repeat(4,minmax(0,104px));justify-content:center;gap:6px;padding:6px 10px;background:var(--card);border-top:1px solid var(--line);box-shadow:0 -2px 10px #0000001f}
#actbar button{margin:0;width:100%;padding:4px 4px;font-size:.78rem}#actbar button:disabled{opacity:.4;cursor:default;filter:none}
#selcount{color:var(--muted);font-size:.88rem;white-space:nowrap}#selcount+.selall{margin-left:10px}
dialog#post{border:0;border-radius:14px;padding:16px;width:min(92vw,360px);background:var(--card);color:var(--ink);box-shadow:0 10px 40px #0005;margin:auto}dialog#post::backdrop{background:#0007}
dialog#post button{display:block;width:100%;margin:8px 0 0}dialog#post small{display:block;color:var(--muted);margin-top:2px}
dialog#dup,dialog#tagd{border:0;border-radius:14px;padding:16px;width:min(92vw,360px);background:var(--card);color:var(--ink);box-shadow:0 10px 40px #0005;margin:auto}dialog#dup::backdrop,dialog#tagd::backdrop{background:#0007}
dialog#dup button{display:block;width:100%;margin:8px 0 0}dialog#dup .sub{color:var(--muted);font-size:.85rem;margin:4px 0 6px;word-break:break-word}
#tagd .sub{color:var(--muted);font-size:.85rem;margin:4px 0 10px}#tagd .tr{display:grid;grid-template-columns:1fr auto auto;gap:6px;align-items:center;margin:6px 0}#tagd .tr button{margin:0;padding:5px 10px;font-size:.8rem}
#tagd .tr span{display:flex;align-items:center;gap:6px}#tagd form button{width:100%;margin-top:10px}
.pcs{display:inline-flex;gap:3px;flex:none}
.pc{height:16px;min-width:16px;border-radius:8px;padding:0 4px;margin:0;font:800 .62rem/14px system-ui,sans-serif;text-align:center;cursor:pointer;flex:none;letter-spacing:-.3px}
.pc-S{background:#fff;border:1px solid #e3d3e6}.pc-S b{color:#c2389e}.pc-S i{color:#f39c12;font-style:normal}
.pc-G{background:#fff;color:#ff7a00;border:1px solid #ff7a00;width:16px;padding:0}
:root[data-theme=dark] .pc-S,:root[data-theme=dark] .pc-G{background:#000}:root[data-theme=dark] .pc-S{border-color:#4a3a4d}@media(prefers-color-scheme:dark){:root:not([data-theme=light]) .pc-S,:root:not([data-theme=light]) .pc-G{background:#000}:root:not([data-theme=light]) .pc-S{border-color:#4a3a4d}}
#fdlg .pf{display:grid;gap:8px}#fdlg .pf label{display:flex;justify-content:space-between;align-items:center;gap:8px}#fdlg .pf select{width:auto;margin:0}
.hint{background:var(--card);border:1px solid var(--line);border-left:4px solid var(--acc);border-radius:10px;padding:8px 10px;margin:0 0 10px;font-size:.85rem;display:flex;gap:8px;align-items:flex-start}.hint p{margin:0;flex:1}.hint button{margin:0;padding:2px 8px;font-size:.8rem;flex:none}
.badge{white-space:nowrap}
.ti{background:none;border:0;color:var(--acc);font-size:1rem;padding:0 4px;margin:0;cursor:pointer;line-height:1}
dialog#info pre{white-space:pre-wrap;font:12px/1.4 ui-monospace,Menlo,Consolas,monospace;max-height:60vh;overflow:auto;background:var(--bg);padding:8px;border-radius:8px;margin-bottom:10px}
.scroll.tall{overflow:auto;overscroll-behavior:contain}
.cfg th:nth-child(3),.cfg td:nth-child(3){display:none}
.cfg td.i:first-child{cursor:pointer;font-weight:600}.cfg td.i:first-child::after{content:" \24D8";color:var(--acc);font-weight:400}
.cfg input[type=text],.cfg select{width:100%;max-width:26em}
#esplogger.cfg th:first-child{border-radius:999px 0 0 999px;padding-left:16px}#esplogger.cfg th:nth-child(2){border-radius:0 999px 999px 0}
#esplogger.cfg td:first-child,#esplogger.cfg th:first-child{white-space:nowrap;width:1%}
#esplogger.cfg td{padding-top:0;padding-bottom:0}.cfg input[type=number]{-moz-appearance:textfield;appearance:textfield}.cfg input::-webkit-outer-spin-button,.cfg input::-webkit-inner-spin-button{-webkit-appearance:none;margin:0}
.cfg input,.cfg select{margin:0}.cfg input:not([type=checkbox]):not([type=radio]),.cfg select{height:28px;box-sizing:border-box;padding-top:2px;padding-bottom:2px}
.nerd{background:transparent;border:1px solid #fff9;border-radius:8px;padding:2px 6px;margin:0 0 0 6px;vertical-align:middle;cursor:pointer}.nerd svg{width:16px;height:16px;fill:#fff;display:block}.nerd.on{background:#fff}.nerd.on svg{fill:var(--acc)}
dialog#fdlg{border:0;border-radius:14px;padding:16px;width:min(92vw,320px);background:var(--card);color:var(--ink);box-shadow:0 10px 40px #0005;margin:auto}dialog#fdlg::backdrop{background:#0007}
#fdlg .fl{display:grid;grid-template-columns:1fr 1fr;gap:6px 12px}#fdlg label{display:flex;gap:6px;align-items:center}
#sortsel{font-size:.85rem;padding:3px 6px;margin-left:auto}#sortsel+#selcount{margin-left:8px}
.kvt{width:100%;border-collapse:collapse;margin-bottom:10px}.kvt td{padding:5px 2px;border-bottom:1px solid var(--line)}.kvt td:first-child{color:var(--muted);padding-right:10px;white-space:nowrap}.kvt td:last-child{text-align:right;font-weight:600}
.kvt.small{font-size:.85rem}.kvt.small td:last-child{font-weight:400}details summary{cursor:pointer;color:var(--acc);margin-bottom:6px}
dialog#info{border:0;border-radius:14px;padding:18px 18px 14px;max-width:min(92vw,480px);background:var(--card);color:var(--ink);box-shadow:0 10px 40px #0005;margin:auto}dialog#info::backdrop{background:#0007}
dialog#info h4{margin-bottom:6px}dialog#info p{margin-bottom:12px}
.num td:not(:first-child){text-align:right}.sub{color:var(--muted)}
.hide{display:none!important}
#prog{position:fixed;left:50%;transform:translateX(-50%);bottom:110px;z-index:8;width:min(92vw,420px);background:var(--card);border:1px solid var(--line);border-radius:12px;padding:10px 12px;box-shadow:0 6px 24px #0003;font-size:.85rem}
#prog-t{white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-bottom:6px}
.pbar{height:6px;border-radius:3px;background:var(--bg);overflow:hidden;margin-top:4px}.pbar i{display:block;height:100%;width:0;background:var(--acc);transition:width .2s}
.pbar.all i{background:var(--acc2)}.pbar i.run{animation:pr 1s linear infinite;background:linear-gradient(90deg,var(--bg),var(--acc),var(--bg));background-size:50% 100%}
@keyframes pr{from{background-position:-50% 0}to{background-position:150% 0}}
@media(max-width:520px){#actbar{grid-template-columns:repeat(4,minmax(0,1fr));gap:3px;padding:6px 4px}#actbar button{font-size:.7rem;padding:4px 0;letter-spacing:-.1px}}
.fhead{flex-wrap:nowrap}#sortsel{min-width:0;max-width:40vw}
#theme,#wxbtn{background:none;border:1px solid var(--line);border-radius:999px;width:32px;height:32px;padding:0;margin:0;display:flex;align-items:center;justify-content:center;color:inherit;flex:none}#theme svg,#wxbtn svg{width:18px;height:18px;fill:currentColor}#wxbtn.on{color:var(--ac,#2a6fb0);border-color:currentColor}body.wxon main{padding-bottom:64px}
#esplogger.filelist th{white-space:nowrap}.cup{display:inline-flex;width:16px;height:16px;flex:none;vertical-align:-3px;margin-left:3px}.cup svg{width:16px;height:16px}
.cup.c1 svg{fill:#d4a017}.cup.c2 svg{fill:#9aa3ad}.cup.c3 svg{fill:#b87333}
.rbar{display:flex;flex-wrap:wrap;gap:8px 12px;align-items:center;margin:0 0 10px}.rbar select{width:auto;margin:0}.rbar .sub{color:var(--muted);font-size:.85rem}.rarch{display:flex;gap:6px;align-items:center;font-size:.9rem}
)====="
#ifndef NO_WEB_RESULTS
R"=====(.rwrap{overflow:auto;background:var(--card);border-radius:12px;border:1px solid var(--line)}
.rtab{border-collapse:separate;border-spacing:0;width:100%;font-size:.88rem;font-variant-numeric:tabular-nums}
.rtab th,.rtab td{padding:7px 8px;text-align:right;white-space:nowrap;border-bottom:1px solid var(--line)}
.rtab th{position:sticky;top:0;background:var(--card);cursor:pointer;font-weight:600;color:var(--muted);z-index:2}.rtab th.on{color:var(--acc)}.rtab td.on{font-weight:700}
.rtab th:first-child,.rtab td:first-child{position:sticky;left:0;background:var(--card);text-align:left;z-index:1}.rtab th:first-child{z-index:3}
.rtab td.rv,.rtab th.rv{text-align:left}.rtab td.rv{color:var(--muted)}.rtab tbody tr{cursor:pointer}.rtab tbody tr:hover td{background:var(--bg)}
@media(max-width:520px){.rtab{font-size:.8rem}.rtab th,.rtab td{padding:6px 5px}}
)====="
#endif
R"=====(
/* Screens tab */)====="
#ifndef NO_WEB_SCREENS
R"=====(
.scard{margin:0 0 12px;display:grid;grid-template-columns:minmax(0,1fr);gap:8px;padding:12px 14px}
.shead{display:flex;align-items:center;justify-content:space-between;gap:4px}
.shead h4{margin:0;font-size:1rem}
.sinfo{font-size:.85rem;margin:-4px 0 0}
.scode{display:flex;gap:8px;align-items:center;font-size:.8rem}
.scode input{flex:1;min-width:0;font:13px ui-monospace,Menlo,Consolas,monospace;margin:0}
.spv{background:var(--bg);border-radius:10px;padding:8px;justify-self:start;max-width:100%}
.spvh b{white-space:nowrap}
.spvh{display:flex;gap:8px;align-items:center;font-size:.85rem;margin-bottom:5px;min-height:20px}
.spg{display:inline-flex;gap:2px}
.spg button{margin:0;padding:0 8px;white-space:nowrap;font-size:.75rem;background:var(--card);color:var(--ink);border:1px solid var(--line)}
.spg button.on{background:var(--acc);color:#fff;border-color:var(--acc)}
.stabs{display:inline-flex;gap:0;border:1px solid var(--line);border-radius:999px;padding:2px;background:var(--card)}
.stabs button{margin:0;padding:5px 16px;font-size:1rem;font-weight:600;border-radius:999px;background:transparent;color:var(--muted);border:0;box-shadow:none;min-width:0}
.stabs button.on{background:var(--acc);color:#fff}
.sprev{display:block;width:auto;max-width:100%;height:auto;image-rendering:pixelated;image-rendering:crisp-edges;background:#fff;border:1px solid var(--line);border-radius:4px}
.sdesc{font-size:.8rem;color:var(--muted);margin-top:5px}
.slist{list-style:none;counter-reset:s;margin:0;display:grid;gap:2px}
.slist li{counter-increment:s;display:flex;flex-wrap:wrap;gap:5px;align-items:center;padding:4px 6px 4px 34px;position:relative;border-radius:8px;cursor:pointer}
.slist li::before{content:counter(s);position:absolute;left:6px;top:50%;margin-top:-11px;width:22px;height:22px;border-radius:50%;background:var(--chip);text-align:center;font:600 .8rem/22px system-ui,sans-serif;color:var(--muted)}
.slist li.on{background:color-mix(in srgb,var(--acc) 10%,transparent)}
.slist li.on::before{background:var(--acc);color:#fff}
.slist select{margin:0;padding:4px 6px;font-size:.88rem;max-width:100%;min-width:0}
.slist li{min-width:0}
.slist .sc{flex:1 1 200px;min-width:0}
.slist .sp,.slist .sp2{flex:0 1 auto}
.sd{display:flex;gap:3px;align-items:center;font-size:.82rem;white-space:nowrap}
.sbtns{display:flex;flex-wrap:wrap;gap:6px;align-items:center}
.sbtns button{margin:0}
.sbtns .button_del{padding:5px 14px}
.sbtns button:disabled{opacity:.4;cursor:default}
.smove{display:flex;gap:2px;margin-left:auto}
.smove .ti{font-size:1.1rem;padding:2px 8px}
.sopt{display:flex;flex-wrap:wrap;gap:6px 16px;padding-top:8px;border-top:1px solid var(--line);font-size:.85rem}
.sopt label{display:flex;gap:6px;align-items:center;min-width:0;max-width:100%}
.sopt select{min-width:0;flex:1 1 auto;margin:0}
.sopt input[type=number]{width:5em;margin:0}
.swarn{color:var(--bad);font-size:.85rem;margin:0}
.bad{color:var(--bad)}
.ok{color:var(--acc2)}
body.scrpg #wx{padding-left:var(--svw,0px)}
body.scrpg main.container{padding:6px 6px 0}
body.scrpg .scard{padding-left:10px;padding-right:10px}
.ssave{position:fixed;z-index:8;left:10px;bottom:8px;display:flex;gap:12px;align-items:center;width:max-content;max-width:calc(100% - 20px)}
.ssave .btn{margin:0;padding:7px 24px}
@media(min-width:760px){.scard{grid-template-columns:minmax(0,1fr) auto;column-gap:18px;align-items:start}
.scard>*{grid-column:1}.scard>.spv{grid-column:2;grid-row:1/span 5;position:sticky;top:56px}.scard>.sopt{grid-column:1/-1}}
@media(max-width:520px){.sbtns .btn,.sbtns .button_del{padding:5px 12px;font-size:.85rem}.srem .n{display:none}}
.shb{display:flex;align-items:center;gap:6px;margin-left:auto}
.sflt{background:none;border:1px solid var(--acc);color:var(--acc);border-radius:12px;font-size:.78rem;padding:1px 10px;cursor:pointer}
.sflt.on{background:var(--acc);color:#fff}
.slist li{flex-wrap:nowrap;overflow-x:auto}
.slist .sc{flex:1 1 120px;min-width:90px;max-width:240px}
.slist .spx{flex:0 1 auto;max-width:125px}
.slist .sst{flex:0 0 auto}
.sx{flex:0 0 auto;margin:0;padding:2px 5px;font-size:.9rem;line-height:1.2;border-radius:6px;background:transparent;color:var(--acc);border:1px solid transparent;box-shadow:none;min-width:0}
.sx:hover:not(:disabled){border-color:var(--acc)}
.sx:disabled{color:var(--muted);opacity:.7}
.stgs{display:flex;gap:2px;flex:0 0 auto}
.stg{margin:0;padding:2px 0;width:24px;text-align:center;font-weight:600;font-size:.78rem;border-radius:6px;background:var(--chip);color:var(--muted);border:1px solid var(--line);box-shadow:none;min-width:0}
.stg.on{background:var(--acc);color:#fff;border-color:var(--acc)}
.stg:disabled{opacity:.55}
.sfld{display:flex;align-items:center;flex:0 1 auto;min-width:0}
@media (max-width:640px){.slist li{flex-wrap:wrap;overflow-x:visible;row-gap:4px}.slist .sc{flex:1 1 140px;max-width:none}.slist .sp,.slist .sp2{flex:1 1 100%;max-width:none}
.slist .sfld{flex:1 1 calc(100% - 40px)}.slist .sfld .spx{flex:1 1 auto;max-width:none}.slist .sx{flex:0 0 32px;text-align:center}.slist .splus{margin-left:auto;padding:4px 14px}.slist li::before{top:6px;margin-top:0}}
.sxx,.splus{margin:0 0 0 2px;padding:2px 7px;font-size:.85rem;line-height:1.2;border-radius:6px;background:transparent;color:var(--muted);border:1px solid var(--line);box-shadow:none;min-width:0}
.splus{color:var(--acc);border-color:var(--acc)}
)====="
#endif
;
constexpr char app_js[] PROGMEM = R"=====(var $=function(i){return document.getElementById(i)},P=location.pathname;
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
// Same notation as the e-paper footer (E_paper.cpp footer()): free space with three digits
// (999kB, 1.84MB, 123MB, 29.3GB, 128GB) and log time 98h / 98d / 23M / 2.8Y.
function mb(kb){var u=['kB','MB','GB'],v=kb,i=0;while(v>=999.5&&i<2){v/=1024;i++}return v.toFixed(i==0||v>=99.95?0:v>=9.995?1:2)+u[i]}
function hrs(h){return h<99?h+'h':h<99*24?Math.floor(h/24)+'d':h<2*8766?Math.floor(h/730.5)+'M':(h/8766).toFixed(1)+'Y'}
function showSd(){var s=S;if(!s)return;if(!s.sd)return chip('c-sd','no SD',1);
var h=hrs(s.storeH),f=mb(s.freeKB);chip('c-sd',M.sd=='mb'?f:h,0,(M.sd=='mb'?h+' logtime':f+' free')+' \u00b7 click to switch')}
function showBat(){var s=S;if(!s)return;var p=s.batPct+' %',v=s.bat.toFixed(2)+' V';chip('c-bat',M.bat=='v'?v:p,0,(M.bat=='v'?p:v)+' \u00b7 click to switch')}
function flip(k,a,b,f){M[k]=M[k]==a?b:a;try{localStorage.setItem('m-'+k,M[k])}catch(e){}f()}
window.addEventListener('DOMContentLoaded',function(){$('c-sd').onclick=function(){flip('sd','h','mb',showSd)};$('c-bat').onclick=function(){flip('bat','pct','v',showBat)}});
)====="
#ifdef AUTO_UPLOAD_SPEEDSURF
R"=====(// Auto upload: the label of the queued files follows the upload task; reload when a file is done.
function upq(s){var q=document.querySelectorAll('.upq'),u=s.up;if(!q.length||!u)return;
var t=u.busy?'uploading '+Math.round(u.bytes/1024)+' KB':'upload queued'+(u.msg&&!/^Uploaded/.test(u.msg)?' \u2013 '+u.msg:'');
q.forEach(function(b,i){b.textContent=i?'upload queued':t;b.title=u.msg?'Last attempt: '+u.msg:'Waiting for the logger (checks every 10 s)'});
if(/^(Uploaded|Rejected)/.test(u.msg)&&!u.busy&&(upq.was||upq.last!==undefined&&upq.last!=u.msg))location.reload();upq.last=u.msg;upq.was=u.busy;
clearTimeout(upq.t);upq.t=setTimeout(function(){if(!document.hidden)status()},u.busy?3000:10000)}
)====="
#else
"function upq(){}\n"
#endif
R"=====(function status(){if(busy)return;fetch('/status.json').then(function(r){return r.json()}).then(function(s){S=s;upq(s);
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
    var c = r.cells[sortCol], t = (sortCol == 2 && c.getAttribute("data-t")) || c.textContent.trim();  //date: sort on the full timestamp
    return (sortCol == 1) ? (parseFloat(t) || 0) : t.toLowerCase();  //size "1.234" (MB) -> number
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
function download(l){var i=0,ok=0;busy=true;(function next(){if(i>=l.length){busy=false;fmUpdate();prog(l.length>1?ok+' of '+l.length+' files downloaded':'Downloaded',100,100);setTimeout(function(){prog(null)},2500);return}
var p=l[i],n=p.replace(/^.*\//,''),q=new XMLHttpRequest(),k=i++;q.open('GET','/dl?f='+encodeURIComponent(p));q.responseType='blob';
var lab=(l.length>1?(k+1)+'/'+l.length+' ':'')+n;prog(lab+' ...',-1,k/l.length*100);
q.onprogress=function(e){if(e.lengthComputable){var f=e.loaded/e.total;prog(lab+' '+Math.round(f*100)+'% ('+(e.total/1048576).toFixed(1)+' MB)',f*100,(k+f)/l.length*100)}};
q.onload=function(){if(q.status==200){ok++;document.querySelectorAll('.sel').forEach(function(c){if(c.value==p)c.checked=false});if($('selall'))$('selall').checked=false;var a=document.createElement('a'),u=URL.createObjectURL(q.response);a.href=u;a.download=n;document.body.appendChild(a);a.click();a.remove();setTimeout(function(){URL.revokeObjectURL(u)},10000)}next()};
q.onerror=function(){next()};q.send()})()}
function selected(){return Array.prototype.filter.call(document.querySelectorAll('.sel'),function(c){return c.checked})}
// The action bar sits just above the weather bar (when that is shown).
function fmPos(){var b=$('actbar'),w=$('wx');if(b)b.style.bottom=(w&&!w.classList.contains('hide')?w.getBoundingClientRect().height:0)+'px'}
if(window.ResizeObserver)new ResizeObserver(fmPos).observe($('wx'));  // the weather bar changes height (wrapping, fonts)
function fmUpdate(){var b=$('actbar');if(!b)return;var l=selected().map(function(c){return c.value}),n=l.length;fmPos();
$('selcount').textContent=n?n+(innerWidth<520?'':' selected'):'';b.querySelectorAll('button').forEach(function(x){x.disabled=x.dataset.act!='add'&&(!n||((x.dataset.act=='post'||x.dataset.act=='tag')&&!gpy(l).length)||(x.dataset.act=='rename'&&n!=1))});
var ss=$('p-ss');if(ss){ss.disabled=!(S&&S.upload);$('p-ss-n').textContent=S&&S.upload?'Sent by the logger to speedsurf.app.':'Needs auto upload and a valid apiKey in Configuration.'}}
function gpy(l){return l.filter(function(v){return /\.gpy$/i.test(v)})}
// Which sessions were posted where (/.posted.txt on the logger): S = SpeedSurf.app, G = GPS-Speedsurfing.
var PS={},PN={S:'SpeedSurf.app',G:'GPS-Speedsurfing'};
function pkey(v){return v.replace(/^.*\//,'').replace(/\.gpy$/i,'').replace(/[$!]$/,'')}
function isP(v,k){var e=PS[pkey(v)];return !!(e&&e[k]!==undefined)}
function loadPosted(cb){fetch('/posted',{cache:'no-store'}).then(function(r){return r.ok?r.text():''}).then(function(x){PS={};x.split(/\r?\n/).forEach(function(l){var f=l.split('\t');if(f.length<2||!PN[f[0]])return;(PS[f[1]]=PS[f[1]]||{})[f[0]]=f[2]||''});cb()}).catch(cb)}
function marked(){loadPosted(function(){chips();fmFilter()})}
function chips(){document.querySelectorAll('.pcs').forEach(function(e){e.remove()});
document.querySelectorAll('.sel').forEach(function(c){var v=c.value;if(!/\.gpy$/i.test(v))return;var e=PS[pkey(v)];if(!e)return;
var w=document.createElement('span');w.className='pcs';
['S','G'].forEach(function(k){if(e[k]===undefined)return;var b=document.createElement('button');b.type='button';b.className='pc pc-'+k;
b.innerHTML=k=='S'?'<b>S</b><i>S</i>':'G';b.title='Posted to '+PN[k]+(e[k]?' '+e[k]:'')+' (tap to remove the mark)';
b.onclick=function(ev){ev.preventDefault();ev.stopPropagation();if(!confirm('Remove the mark "posted to '+PN[k]+'" for '+pkey(v)+'?\n(Nothing is deleted on '+PN[k]+'.)'))return;
fetch('/fileop',{method:'POST',body:new URLSearchParams({act:'unpost',svc:k,files:v})}).then(marked)};w.appendChild(b)});
c.parentNode.insertBefore(w,c.parentNode.querySelector('.bline'))})}
function hint(){var t=$('esplogger');if(!t||!$('actbar').querySelector('[data-act=tag]'))return;try{if(localStorage.getItem('taghint'))return}catch(e){}if(!gpy(Array.prototype.map.call(document.querySelectorAll('.sel'),function(c){return c.value})).length)return;
var h=document.createElement('div');h.className='hint';h.innerHTML='<p><b>New:</b> the logger now remembers which sessions were posted to SpeedSurf.app or GPS-Speedsurfing. Sessions you posted before are not known yet: select them and use <b>Tag</b> to mark them, so they are not posted twice.</p><button type="button">OK</button>';
h.querySelector('button').onclick=function(){try{localStorage.setItem('taghint','1')}catch(e){}h.remove()};t.parentNode.insertBefore(h,t)}
// Some of the files were posted there before: post only the new ones, or all of them again.
// k '*': any site (used before a download), otherwise S or G.
function dupCheck(k,l,go){var has=function(v){return k=='*'?isP(v,'S')||isP(v,'G'):isP(v,k)},vb=k=='*'?'Download':'Post',done=l.filter(has),fresh=l.filter(function(v){return !has(v)});if(!done.length)return go(l);
var d=$('dup'),n=$('dup-new'),a=$('dup-all');$('dup-t').textContent=(l.length==1?'Already posted':'Some files already posted')+(PN[k]?' to '+PN[k]:'');
$('dup-x').textContent=l.length==1?pkey(l[0])+(PS[pkey(l[0])][k]?' was posted on '+PS[pkey(l[0])][k]:' was posted before')+'. '+vb+' it again?':done.length+' of '+l.length+' files were posted before: '+done.map(pkey).join(', ');
n.style.display=fresh.length?'':'none';n.textContent='Only the new '+(fresh.length==1?'file':fresh.length+' files');a.textContent=l.length==1?vb+' again':'All '+l.length+' files, also again';
n.onclick=function(){d.close();go(fresh)};a.onclick=function(){d.close();go(l)};d.showModal()}
function post(act,l){if(!l.length)return;
fetch('/fileop',{method:'POST',body:new URLSearchParams({act:'upload',files:l.join('\n')})}).then(function(r){return r.json()}).then(function(j){
if(j.skipped)alert(j.done+' queued, '+j.skipped+' skipped');location.reload()}).catch(function(){alert('No answer from the logger')})}
function fmRun(act){var l=selected().map(function(c){return c.value});if(!l.length)return;
if(act=='post'){fmUpdate();return $('post').showModal()}
if(act=='tag'){var g=gpy(l);$('tag-n').textContent=g.length+' .gpy file'+(g.length==1?'':'s')+' selected. Only marks them here; nothing is sent.';$('tagd').dataset.f=g.join('\n');return $('tagd').showModal()}
if(act=='upload'){$('post').close();return dupCheck('S',gpy(l),function(x){post(act,x)})}
if(act=='download')return dupCheck('*',l,function(x){document.querySelectorAll('.sel').forEach(function(c){if(c.checked&&x.indexOf(c.value)<0)c.checked=false});fmUpdate();var g=gpy(l);download(x);if(g.length&&$('actbar').querySelector('[data-act=tag]')){$('tag-n').textContent='Downloaded '+x.length+' of '+l.length+' selected file'+(l.length==1?'':'s')+'. Mark the '+g.length+' .gpy file'+(g.length==1?'':'s')+' as posted, so you can see later which ones you already uploaded? Only marks them here.';$('tagd').dataset.f=g.join('\n');$('tagd').showModal()}});
if(act=='delete'){var cf=l.some(function(f){return /(^|\/)config(_backup)?\.txt$/.test(f)});
if(!confirm(cf?'Delete '+l.length+' file(s), including a config file?\n\nWithout config.txt the logger starts with default settings (no Wi-Fi name and password). You can set it up again on the Configuration page or upload a config.txt.':'Delete '+l.length+' file(s)?'))return}
var extra={};if(act=='rename'){var o=l[0].replace(/^.*\//,''),nn=prompt('New name for '+o,o);if(!nn||nn==o)return;nn=nn.trim();
if(!/\.[A-Za-z0-9]+$/.test(nn))nn+=o.replace(/^[^.]*/,'');if(/[\/\\]/.test(nn))return alert('No / or \\ in the name');extra.to=nn}
fetch('/fileop',{method:'POST',body:new URLSearchParams(Object.assign({act:act,files:l.join('\n')},extra))}).then(function(r){return r.json()}).then(function(j){
if(j.skipped)alert(act=='rename'?'Rename failed (name in use or not allowed)':j.done+' done, '+j.skipped+' skipped');location.reload()}).catch(function(){alert('No answer from the logger')})}
window.addEventListener('DOMContentLoaded',function(){var t=$('esplogger');if(!t||!t.classList.contains('filelist'))return;
document.querySelectorAll('.sel').forEach(function(c){c.addEventListener('change',fmUpdate);var n=c.value;
if(/\$\.gpy$/i.test(n))c.parentNode.insertAdjacentHTML('beforeend','<span class="bline"><small class="badge upq">upload queued</small></span>');
else if(/!\.gpy$/i.test(n))c.parentNode.insertAdjacentHTML('beforeend','<span class="bline"><small class="badge" style="background:var(--bad)">rejected by server</small></span>')});
$('selall').addEventListener('change',function(){var on=this.checked;document.querySelectorAll('.sel').forEach(function(c){c.checked=on&&c.closest('tr').style.display!='none'});fmUpdate()});
['actbar','post'].forEach(function(i){if($(i))$(i).addEventListener('click',function(e){var a=e.target.getAttribute('data-act');if(a=='add')return location.href='/upload';if(a)fmRun(a)})});fmUpdate();addEventListener('resize',fmPos);fmTools();
['post','dup'].forEach(function(i){if($(i))$(i).addEventListener('click',function(e){if(e.target==$(i))$(i).close()})});
$('tagd').addEventListener('click',function(e){if(e.target==$('tagd'))return $('tagd').close();var t=e.target.closest('[data-t]');if(!t)return;var d=t.dataset.t,f=$('tagd').dataset.f;$('tagd').close();
Promise.all(d.slice(1).split('').map(function(k){return fetch('/fileop',{method:'POST',body:new URLSearchParams({act:d[0]=='+'?'posted':'unpost',svc:k,files:f})})})).then(marked)});
loadPosted(function(){chips();fmFilter();hint()})});
function ext(v){var m=v.toLowerCase().match(/[$!]?\.([a-z0-9]+)$/);return m?m[1]:'other'}
function pf(){var p={};try{p=JSON.parse(localStorage.getItem('pf'))||{}}catch(e){}return p}
function fmFilter(){var f=[];try{f=JSON.parse(localStorage.getItem('ext'))||[]}catch(e){}var p=pf(),pa=p.S||p.G;
document.querySelectorAll('.sel').forEach(function(c){var v=c.value,show=(!f.length||f.indexOf(ext(v))>=0)&&(!pa||/\.gpy$/i.test(v)&&['S','G'].every(function(k){return !p[k]||(p[k]=='y')==isP(v,k)}));c.closest('tr').style.display=show?'':'none';if(!show)c.checked=false});
var t=[];if(f.length)t.push('.'+f.join(', .'));['S','G'].forEach(function(k){if(p[k])t.push((p[k]=='y'?'':'not ')+'posted to '+PN[k])});
$('fbtn').classList.toggle('on',t.length>0);$('fbtn').title=t.length?'Showing: '+t.join('; '):'Filter';fmUpdate()}
function fmTools(){var h=document.querySelector('.fhead');if(!h||$('fbtn'))return;
var exts={};document.querySelectorAll('.sel').forEach(function(c){exts[ext(c.value)]=1});
var b=document.createElement('button');b.type='button';b.id='fbtn';b.className='nerd';b.innerHTML='<svg viewBox="0 0 24 24"><path d="M3 4h18l-7 8v6l-4 2v-8z"/></svg>';
h.querySelector('h3').nextSibling.after(b);
var o=document.createElement('select');o.id='sortsel';o.title='Sort';
[['2d','Newest first'],['2a','Oldest first'],['0a','Name A-Z'],['0d','Name Z-A'],['1d','Largest first'],['1a','Smallest first']].forEach(function(x){var e=document.createElement('option');e.value=x[0];e.textContent=x[1];o.appendChild(e)});
o.onchange=function(){sortCol=+o.value[0];sortDesc=o.value[1]=='d';sortTable()};b.after(o);
var d=$('fdlg');d.querySelector('.fl').innerHTML='';Object.keys(exts).sort().forEach(function(x){var l=document.createElement('label');l.innerHTML='<input type="checkbox" value="'+x+'"> .'+x;d.querySelector('.fl').appendChild(l)});
b.onclick=function(){var f=[],p=pf();try{f=JSON.parse(localStorage.getItem('ext'))||[]}catch(e){}d.querySelectorAll('input').forEach(function(i){i.checked=f.indexOf(i.value)>=0});d.querySelectorAll('[data-p]').forEach(function(s){s.value=p[s.dataset.p]||''});d.showModal()};
d.querySelector('[data-f=ok]').onclick=function(){var f=[],p={};d.querySelectorAll('input:checked').forEach(function(i){f.push(i.value)});d.querySelectorAll('[data-p]').forEach(function(s){if(s.value)p[s.dataset.p]=s.value});try{localStorage.setItem('ext',JSON.stringify(f));localStorage.setItem('pf',JSON.stringify(p))}catch(e){}d.close();fmFilter()};
d.querySelector('[data-f=all]').onclick=function(){try{localStorage.removeItem('ext');localStorage.removeItem('pf')}catch(e){}d.close();fmFilter()};
d.addEventListener('click',function(e){if(e.target==d)d.close()});fmFilter()}

)====="
#ifndef NO_WEB_RESULTS
R"=====(// ---- Results page (/results): sessions with a .txt result file, ranked ----
function vh(){return window.visualViewport?Math.min(innerHeight,visualViewport.height+visualViewport.offsetTop):innerHeight}
function skey(v){return v.replace(/\.[^.\/]+$/,"").replace(/\s*\(\d+\)$/,"").replace(/[$!]$/,"").replace(/\s*\(\d+\)$/,"").toLowerCase()}
function sdata(x,name,mtime){var L=x.split(/\r?\n/),g=function(re){for(var i=0;i<L.length;i++){var m=L[i].match(re);if(m)return m}return null};
var unit=(g(/(knots|km\/h)/)||[,''])[1].replace('knots','kn'),avg=[],best={};
L.forEach(function(l,i){var m=l.match(/^([\d.]+) \S+ avg 5_best_runs/);if(m)avg.push(+m[1]);
m=l.match(/^([\d.]+) \S+ .*?\b(S\d+|M\d+|Alfa\d+)\s*(CNO.*)?$/);if(m){var k=m[2];if(!best[k]||+m[1]>best[k])best[k]=+m[1]}});
var ver=null;L.forEach(function(l,i){if(/^T5 MAC/.test(l))ver=(L[i+1]||'').trim()});
var tot=+((g(/Total time : (\d+)/)||[,0])[1]),dist=+((g(/Total distance : (\d+)/)||[,0])[1]);
var base=name.replace(/^.*\//,'').replace(/\.txt$/i,''),st=null,m=null;
// Time in the file name: 2026-08-11_07-33 (this firmware), or compact digits
// (10: YYMMDDhhmm or DDMMhhmmss, 12: YYYYMMDDhhmm). The .txt's own timestamp
// (written at the end of the session) decides which reading fits, and whether
// the name holds the start or the end of the session.
var mt=null,q=mtime&&mtime.match(/(\d{4})-(\d{2})-(\d{2})\s+(\d{2}):(\d{2})(?::(\d{2}))?/);if(q)mt=new Date(+q[1],q[2]-1,+q[3],+q[4],+q[5],+(q[6]||0));
var cand=[],ok=function(d,mo,da,h,mi,se){var D=new Date(d,mo-1,da,h,mi,se||0);return mo>=1&&mo<=12&&da>=1&&da<=31&&h<24&&mi<60&&(se||0)<60&&D.getDate()==da?D:null};
m=base.match(/(\d{4})[_-](\d{2})[_-](\d{2})[_-](\d{2})[_-]?(\d{2})/);if(m)cand.push(ok(+m[1],+m[2],+m[3],+m[4],+m[5]));
else if((m=base.match(/(\d{12})(?!\d)/))){var v=m[1];cand.push(ok(+v.slice(0,4),+v.slice(4,6),+v.slice(6,8),+v.slice(8,10),+v.slice(10,12)))}
else if((m=base.match(/(\d{10})(?!\d)/))){var v=m[1],y=mt?mt.getFullYear():new Date().getFullYear();
cand.push(ok(2000+ +v.slice(0,2),+v.slice(2,4),+v.slice(4,6),+v.slice(6,8),+v.slice(8,10)));
cand.push(ok(y,+v.slice(2,4),+v.slice(0,2),+v.slice(4,6),+v.slice(6,8),+v.slice(8,10)))}
cand=cand.filter(Boolean);var best1=null,err=1e18;
cand.forEach(function(c){[[c,0],[new Date(c.getTime()-tot*1000),1]].forEach(function(o){var e=mt?Math.abs(mt-(o[0].getTime()+tot*1000)):0;if(e<err){err=e;best1=o[0]}})});
st=best1;
var dev=(m?base.replace(m[0],''):base).replace(/_\d+$/,'').replace(/[_-]+[0-9A-F]{12}\b/i,'').replace(/^[_-]+|[_-]+$/g,'')||(S&&S.name)||'-';
var chip=(g(/Ublox (M\d{1,2})\b/)||g(/\b(M(?:8|9|10))\b/)||[,''])[1],rate=(g(/Sample rate : (\d+)/)||[,''])[1];
return{L:L,g:g,ver:ver,dev:dev,st:st,tot:tot,dist:dist,unit:unit,chip:chip,rate:rate,s2:best.S2||0,s10:best.S10||0,a5:avg[1]||0,alfa:best.Alfa500||0,nm:best.M1852||0,h1:best.S3600||avg[3]||0}}
function session(x,name,mtime){var D=sdata(x,name,mtime),L=D.L,g=D.g,ver=D.ver,dev=D.dev,st=D.st,tot=D.tot,dist=D.dist,unit=D.unit,best={S2:D.s2,Alfa500:D.alfa,M1852:D.nm},avg=[0,D.a5,0,D.h1];
var hm=function(d){return('0'+d.getHours()).slice(-2)+':'+('0'+d.getMinutes()).slice(-2)},dur=function(s){return Math.floor(s/3600)+'h'+('0'+Math.floor(s%3600/60)).slice(-2)};
var f=function(v){return v?v.toFixed(2)+' '+unit:'-'};
var chip=D.chip,rate=D.rate;
var rows=[['Device',dev],['Date',st?st.toLocaleDateString(undefined,{weekday:'short',day:'numeric',month:'short',year:'numeric'}):'-'],
['Time',st?hm(st)+' - '+hm(new Date(st.getTime()+tot*1000))+' ('+dur(tot)+')':(tot?dur(tot):'-')],
['2 s max',f(best.S2)],['5 x 10 s avg',f(avg[1])],['Distance',dist?(dist/1000).toFixed(2)+' km':'-'],
['Alfa 500',f(best.Alfa500)],['Nautical mile',f(best.M1852)],['1 hour',f(avg[3])]];
var more=[['GPS',(chip||'GPS')+(rate?' · '+rate+' Hz':'')],
['GNSS',((g(/GNSS = ([^\n]+)/)||[,'-'])[1]).trim()],['Sats (avg)',(function(){var n=[];L.forEach(function(l){var m=l.match(/nr Sat: (\d+)/);if(m)n.push(+m[1])});return n.length?Math.round(n.reduce(function(a,b){return a+b},0)/n.length):'-'})()],
['Firmware',ver||'-']];
var w=document.createElement('div'),tb=function(r,c){return'<table class="kvt'+(c||'')+'">'+r.map(function(x){return'<tr><td>'+x[0]+'</td><td>'+x[1]+'</td></tr>'}).join('')+'</table>'};
w.innerHTML=tb(rows)+tb(more,' small')+'<details><summary>Full text</summary><pre></pre></details>';w.querySelector('pre').textContent=x;return w}
var RM=[['s2','2 s'],['s10','10 s'],['a5','5×10 s'],['alfa','Alfa'],['nm','NM'],['h1','1 h'],['dist','km']];
var CUP='<svg viewBox="0 0 24 24"><path d="M7 3h10v2h3v3a4 4 0 0 1-4 4h-.3A5 5 0 0 1 13 14.9V18h3v3H8v-3h3v-3.1A5 5 0 0 1 8.3 12H8a4 4 0 0 1-4-4V5h3zm0 4H6v1a2 2 0 0 0 1 1.7zm10 0v2.7A2 2 0 0 0 18 8V7z"/></svg>';
function cup(r,t){return r&&r<4?'<span class="cup c'+r+'" title="'+(t||'')+'">'+CUP+'</span>':''}
function resLoad(prog,done){var C={};try{C=JSON.parse(localStorage.getItem('res'))||{}}catch(e){}
fetch('/files.json',{cache:'no-store'}).then(function(r){return r.json()}).then(function(list){var N={},todo=[];
list.forEach(function(f){var k=f.p+'|'+f.s+'|'+f.t;if(C[k])N[k]=C[k];else todo.push(f)});var i=0;
(function next(){if(i>=todo.length){try{localStorage.setItem('res',JSON.stringify(N))}catch(e){}return done(list.map(function(f){var d=N[f.p+'|'+f.s+'|'+f.t];if(d){d.p=f.p;d.t=f.t}return d}).filter(Boolean))}
var f=todo[i++];if(prog)prog(i,todo.length);fetch('/dl?f='+encodeURIComponent(f.p)).then(function(r){return r.text()}).then(function(x){
if(/avg 5_best_runs|Total time/.test(x)){var D=sdata(x,f.p,f.t);N[f.p+'|'+f.s+'|'+f.t]={dev:D.dev,st:D.st?D.st.getTime():0,tot:D.tot,dist:D.dist/1000,unit:D.unit,s2:D.s2,s10:D.s10,a5:D.a5,alfa:D.alfa,nm:D.nm,h1:D.h1}}
else N[f.p+'|'+f.s+'|'+f.t]={none:1}}).catch(function(){}).then(next)})()}).catch(function(){done([])})}
function resUnit(R){return S&&S.unit?S.unit:(R[0]&&R[0].unit)||'kn'}
function resConv(d,k,u){var v=d[k]||0;if(k=='dist'||!v||!d.unit||d.unit==u)return v;return u=='kn'?v/1.852:v*1.852}
// rank per device: {path:{metric:rank}}
function resRanks(R,u,byDev){var out={};var g={};R.forEach(function(d){if(d.none)return;var k=byDev?d.dev:'*';(g[k]=g[k]||[]).push(d)});
Object.keys(g).forEach(function(k){RM.forEach(function(m){g[k].filter(function(d){return resConv(d,m[0],u)>0}).sort(function(a,b){return resConv(b,m[0],u)-resConv(a,m[0],u)}).slice(0,3).forEach(function(d,i){(out[d.p]=out[d.p]||{})[m[0]]=i+1})})});return out}
function resPage(){var box=$('res');if(!box)return;var R=[],u,sortK='st',dev='',arch=true;try{var o=JSON.parse(localStorage.getItem('resv'))||{};sortK=o.k||'st';dev=o.d||'';if(o.a===false)arch=false}catch(e){}
function save(){try{localStorage.setItem('resv',JSON.stringify({k:sortK,d:dev,a:arch}))}catch(e){}}
function draw(){var rows=R.filter(function(d){return !d.none&&(!dev||d.dev==dev)&&(arch||!/^\/Archive\//.test(d.p))}),devs={};R.forEach(function(d){if(!d.none)devs[d.dev]=1});
var rk=resRanks(rows,u,!dev),all=!dev&&Object.keys(devs).length>1;
rows.sort(function(a,b){return sortK=='st'?(b.st||0)-(a.st||0):resConv(b,sortK,u)-resConv(a,sortK,u)});
var h='<div class="rbar"><select id="rdev"><option value="">All devices</option>'+Object.keys(devs).sort().map(function(x){return'<option'+(x==dev?' selected':'')+'>'+x.replace(/</g,'&lt;')+'</option>'}).join('')+'</select>'+
'<label class="rarch"><input type="checkbox" id="rarch"'+(arch?' checked':'')+'> incl. archive</label><span class="sub">'+rows.length+' sessions · '+u+'</span></div>';
h+='<div class="scroll tall rwrap"><table class="rtab"><thead><tr><th data-k="st"'+(sortK=='st'?' class="on"':'')+'>Date</th>'+(all?'<th class="rv">Device</th>':'')+RM.map(function(m){return'<th data-k="'+m[0]+'"'+(sortK==m[0]?' class="on"':'')+'>'+m[1]+'</th>'}).join('')+'</tr></thead><tbody>';
rows.forEach(function(d){var dt=d.st?new Date(d.st):null,r=rk[d.p]||{};
h+='<tr data-p="'+d.p.replace(/"/g,'&quot;')+'"><td class="rd">'+(dt?MON[dt.getMonth()]+'-'+('0'+dt.getDate()).slice(-2)+(dt.getFullYear()==new Date().getFullYear()?'':' '+dt.getFullYear()):d.p.replace(/^.*\//,''))+'</td>'+(all?'<td class="rv">'+d.dev+'</td>':'')+
RM.map(function(m){var v=resConv(d,m[0],u);return'<td'+(sortK==m[0]?' class="on"':'')+'>'+(v?v.toFixed(m[0]=='dist'?1:2):'–')+cup(r[m[0]])+'</td>'}).join('')+'</tr>'});
h+='</tbody></table></div>';if(!rows.length)h+='<p class="sub">No sessions with a result file (.txt) found.</p>';box.innerHTML=h;
$('rdev').onchange=function(){dev=this.value;save();draw()};$('rarch').onchange=function(){arch=this.checked;save();draw()};
box.querySelectorAll('th[data-k]').forEach(function(t){t.onclick=function(){sortK=t.dataset.k;save();draw()}});
box.querySelectorAll('tbody tr').forEach(function(tr){tr.onclick=function(){var p=tr.dataset.p,d=R.filter(function(x){return x.p==p})[0];fetch('/dl?f='+encodeURIComponent(p)).then(function(r){return r.text()}).then(function(x){
$('info-t').textContent=p.replace(/^.*\//,'').replace(/\.txt$/i,'');$('info-x').innerHTML='';$('info-x').appendChild(session(x,p,d?d.t:''));var D=$('info');D.showModal();if(document.activeElement)document.activeElement.blur();D.scrollTop=0})}});
var rf=function(){var w=box.querySelector('.rwrap');if(!w)return;var wx=$('wx'),b=wx&&!wx.classList.contains('hide')?wx.offsetHeight:0;w.style.maxHeight=Math.max(200,vh()-w.getBoundingClientRect().top-b-14)+'px'};window.fitList=rf;rf();addEventListener('resize',rf)}
resLoad(function(i,n){box.innerHTML='<p class="sub">Reading session '+i+' of '+n+'… (only the first time)</p>'},function(r){R=r;u=resUnit(R);draw()})}
var MON='Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec'.split(' ');
window.addEventListener('DOMContentLoaded',function(){if($('res'))resPage()});
)====="
#endif
#ifndef NO_WEB_SCREENS
R"=====(// Screens tab: stat and speed screens (firmware Screen_def.h)
var SPAR=['1s','2s','10s','0.5h','1h','100m','250m','500m','NM','Alfa','Trk'],
SDIST=['100m','250m','500m','NM','Alfa'],
LVAR=['act','run','max','avg','min'],LVARN={act:'current',run:'this run',max:'session best',avg:'average top 5',min:'5th of top 5'},
LEXT=['dist','rdist','gate','exit','tdis','ttime','clock','auto'],LEXTN={auto:'Automatic: 10s run \u21c4 avg, NM after 1852 m, distance every 10 km',dist:'Distance total (km)',rdist:'Distance this run (m)',gate:'Alfa gate',exit:'Alfa exit',tdis:'Track: distance to the line',ttime:'Track: time',clock:'Clock'},
LDEF={'1':'auto: 10s run \u21c4 avg, gate \u21c4 exit, Alfa \u21c4 Alfa max, NM run \u21c4 max, distance','2':'10s run \u21c4 10s avg','3':'gate \u21c4 exit, then Alfa \u21c4 Alfa max','4':'NM run \u21c4 NM max','5':'distance','6':'2s max \u21c4 10s max','7':'500m run \u21c4 500m max (Alfa after a jibe)','8':'1h act \u21c4 1h max (Alfa after a jibe)','9':'auto: 10s, NM, 1h act \u21c4 max, Alfa','A':'2s run \u21c4 2s max','B':'2s run \u21c4 2s max','C':'speed only','D':'clock','E':'clock','F':'track distance \u21c4 time'},
FNAME=['font 0','font 1','large','large','large + bar'],
CPART={'1s':'1','2s':'2','10s':'X','0.5h':'T','1h':'H','100m':'C','250m':'Q','500m':'D','NM':'N','Alfa':'A','Trk':'K',dist:'S',rdist:'R',gate:'G',exit:'E',tdis:'L',ttime:'P',clock:'O',auto:'U'},
// Old large screens (code + l/b) become L screens with the values they showed.
LCONV={'1':['auto'],'9':['auto'],'2':['10s.run','10s.avg'],'3':['Alfa.run','Alfa.max'],'4':['NM.run','NM.max'],'5':['dist'],'6':['2s.max','10s.max'],'7':['500m.run','500m.max'],'8':['1h.act','1h.max'],'A':['2s.run','2s.max'],'B':['2s.run','2s.max'],'C':[],'D':['clock'],'E':['clock'],'F':['tdis','ttime']},
CVAR={act:'c',run:'r',max:'m',avg:'a',min:'l'},
STAT={'1':'2 s + 10 s: best, 5th, average','2':'Distance, NM, 0.5 h / 1 h, Alfa','3':'Best 100 m, 250 m, 500 m, Alfa','4':'Runs overview: average + 5 best','5':'Top 5','6':'Dashboard: everything at once','7':'Graph of the runs','8':'Top 5','9':'Top 5','A':'Top 5','B':'2 s + 10 s: last, best, average','C':'Track details','D':'Top 5 track (1-5)','E':'Top 5 track (6-10)','F':'Top 5','G':'Top 5','H':'Last run: 100 m, 250 m, 500 m, Alfa','I':'Best 1 s, 2 s, 10 s, NM','J':'Last run: 1 s, 2 s, 10 s, NM','K':'Distance + average 2 s, 10 s, 500 m'},
SPEED={'1':'Auto: 10 s run, Alfa, NM, distance','2':'Run + average of the 5 best','3':'Alfa 500 (gate, exit)','4':'NM: best + current','5':'Distance','6':'Two bests side by side','7':'500 m (+ Alfa after a jibe)','8':'1 hour (+ Alfa after a jibe)','9':'Auto: 10 s, NM, 1 h, Alfa','A':'This run + session best','B':'This run + session best + distance','C':'Speed only','D':'Speed + bar on top','E':'Speed + bar on top','F':'Track: distance to the line','L':'Large'},
STOP5={'5':'Alfa','8':'500m','9':'10s','A':'2s','F':'100m','G':'NM'};
var TOP5C={'Alfa':'5','500m':'8','10s':'9','2s':'A','100m':'F','NM':'G'},
STB=[['T:top5','Top 5 (choose parameter)'],['T:graph','Graph (choose parameter)'],['T:runs','Runs overview'],['T:dash','Dashboard']],
SPB=['1','2','6','A','B','C'],TCODE={top5:'9',graph:'7',runs:'4',dash:'6'};
function stTpl(c){if(STOP5[c])return 'T:top5';if(c=='7')return 'T:graph';if(c=='4')return 'T:runs';if(c=='6')return 'T:dash';return c}
function setTop5(e,p){if(TOP5C[p]){e.c=TOP5C[p];e.p1=''}else{e.c='9';e.p1=p}}
function scrDef(stat,c){if(stat){if(STOP5[c])return STOP5[c];if(c=='4'||c=='7')return '10s';return ''}if(c=='2'||c=='A'||c=='B')return c=='2'?'10s':'2s';if(c=='6')return '2s';return ''}
function scrOk(stat,c,p,second,large){if(!p)return true;if(large)return !stat;var q=pPart(p);if(LEXT.indexOf(q)>=0)return false;return scrOk0(stat,c,q,second)}
var SCRD={font:0};  // screens.json of the page (speed_large_font decides screens without letters)
// Template of a speed screen: its letters l/b/t, or else speed_large_font (0 = bt, 1 = b, 2 = l, 4 = lb).
// speed_screen_time: 0 (magnet only) or a multiple of param_interval, at least two values long.
function scrStimes(p,cur){var b=p>0?p:1,o=[0];for(var t=p>0?2*p:1;t<=Math.max(120,cur||0);t+=b)o.push(t);return o}
function scrSnap(D,p){var o=scrStimes(p,D.stime);if(o.indexOf(D.stime)>=0)return false;var n=o.filter(function(t){return t>=D.stime})[0];D.stime=n==null?o[o.length-1]:n;return true}
function scrSty(e){var f=SCRD.font;return e.set?{L:e.L,B:e.B,T:e.T}:{L:f>=2,B:f<=1||f==4,T:f==0}}
function scrLarge(e){return scrSty(e).L}
function scrToL(e){var y=scrSty(e),a=scrPs(e),c=e.c;if(c!='L'){if(!a.length)a=(LCONV[c]||[]).slice();else if(c=='6'&&a.length<=2&&a.every(scrPlain))a=[a[0]+'.max',(a[1]||'10s')+'.max'];
else if(a.length==1&&scrPlain(a[0])&&'2AB'.indexOf(c)>=0)a=[a[0]+'.run',a[0]+(c=='2'?'.avg':'.max')];if('13789'.indexOf(c)>=0)e.al=true}
e.c='L';e.set=true;e.L=true;e.B=y.B;e.T=false;scrSetPs(e,a.slice(0,4));if(y.T)scrClock(e,true)}
// Large: the clock is a visible alternating value (also after Auto, or after the default 10s run / avg).
function scrClock(e,on){var a=scrPs(e),i=a.indexOf('clock');if(on&&i<0&&a.length<4){if(!a.length&&e.c=='L')a=['10s.run','10s.avg'];a.push('clock')}if(!on&&i>=0)a.splice(i,1);e.T=false;scrSetPs(e,a)}
function scrToN(e){var a=scrPs(e);e.set=true;e.L=false;e.B=scrSty(e).B;e.T=a.indexOf('clock')>=0||e.T;if(a[0]=='auto'){e.c='1';e.al=false;scrSetPs(e,[])}else{var p=a.map(pPart).filter(function(x){return SPAR.indexOf(x)>=0})[0]||'';e.c='2';scrSetPs(e,p&&p!='10s'?[p]:[])}}
function scrBar(e){return scrSty(e).B}
function scrLName(x){return LEXTN[x]||x.replace(/\.(act|run|max|avg|min)$/,' $1')}
function scrPs(e){return [e.p1,e.p2,e.p3,e.p4].filter(function(x){return x})}
function scrSetPs(e,a){e.p1=a[0]||'';e.p2=a[1]||'';e.p3=a[2]||'';e.p4=a[3]||''}
function scrPlain(x){return x.indexOf('.')<0&&SPAR.indexOf(x)>=0}
// Number of alternating values of a large speed screen (as fillLargeSpeed in E_paper.cpp).
function scrCount(e){var a=scrPs(e);var n=a.length;if(a[0]=='auto')n=1+a.length;else if(!n)n=e.c=='C'?0:'5DE'.indexOf(e.c)>=0?1:2;else if(e.c=='6'&&n<=2&&a.every(scrPlain))n=2;else if(n==1&&scrPlain(a[0])&&'2AB'.indexOf(e.c)>=0)n=2;
return Math.min(4,n+(e.set&&e.T&&a.indexOf('clock')<0?1:0))}
function scrLOpts(sel,first){var h=first?'<optgroup label="Automatic"><option value="auto" title="'+LEXTN.auto+'"'+(sel=='auto'?' selected':'')+'>Auto</option></optgroup>':'',S={dist:'distance',rdist:'run distance',gate:'gate',exit:'exit',tdis:'line distance',ttime:'track time',clock:'clock'};SPAR.forEach(function(p){h+='<optgroup label="'+p+'">'+LVAR.filter(function(v){return p!='Trk'||(v!='act'&&v!='run')}).map(function(v){return '<option value="'+p+'.'+v+'" title="'+LVARN[v]+'"'+(sel==p+'.'+v?' selected':'')+'>'+p+' '+v+'</option>'}).join('')+'</optgroup>'});
return h+'<optgroup label="Other">'+LEXT.filter(function(x){return x!='auto'}).map(function(x){return '<option value="'+x+'" title="'+LEXTN[x]+'"'+(sel==x?' selected':'')+'>'+S[x]+'</option>'}).join('')+'</optgroup>'}
function scrOk0(stat,c,p,second){if(!p)return true;if(stat){if(second)return false;if(STOP5[c]||c=='4')return true;if(c=='7')return p!='0.5h'&&p!='1h'&&p!='Trk';return false}
if(p=='Trk')return false;if(c=='6')return true;if(second)return false;return c=='2'||c=='A'||c=='B'}
// Compact notation (Screen_def.h): "2rXm" = 2s.run + 10s.max. Returns the long names, or null.
function scrCompact(t){var P={},V={},o=[],i=0;for(var k in CPART)P[CPART[k]]=k;for(var k in CVAR)V[CVAR[k]]=k;t=(t||'').replace(/\s/g,'');if(!t)return null;
while(i<t.length){var p=P[t[i++]];if(!p)return null;if(i<t.length&&/[a-z]/.test(t[i])){var v=V[t[i++]];if(!v||SPAR.indexOf(p)<0)return null;p+='.'+v}o.push(p)}return o}
function scrCode(x){if(!x)return '';var m=/^(.*)\.(act|run|max|avg|min)$/.exec(x);return m?CPART[m[1]]+CVAR[m[2]]:CPART[x]||''}
function pPart(x){return (x||'').replace(/\.(act|run|max|avg|min)$/,'')}
function scrPar(t){t=(t||'').trim();var v='',i=t.lastIndexOf('.');if(i>0&&LVAR.indexOf(t.slice(i+1).toLowerCase())>=0){v=t.slice(i+1).toLowerCase();t=t.slice(0,i)}var p=scrPar1(t);return p?p+(v&&SPAR.indexOf(p)>=0?'.'+v:''):''}
function scrPar1(t){t=(t||'').trim().toLowerCase();if(LEXT.indexOf(t)>=0)return t;if(t=='klok'||t=='time')return 'clock';var al={'30m':'0.5h','30min':'0.5h','1800s':'0.5h','.5h':'0.5h','1/2h':'0.5h','½h':'0.5h','60m':'1h','3600s':'1h','1852m':'NM','mile':'NM','alpha':'Alfa','alp':'Alfa','track':'Trk'};if(al[t])return al[t];for(var i=0;i<SPAR.length;i++)if(SPAR[i].toLowerCase()==t)return SPAR[i];return ''}
function scrParse(s,stat){var out=[],i=0;s=s||'';while(i<s.length){var c=s[i++];if(!/[1-9A-Z]/.test(c))continue;var e={c:c,p1:'',p2:'',p3:'',p4:'',d:false,set:false,L:false,B:false,T:false,al:false},arr=[];
function sty(){var j=i;while(s[j]==' ')j++;if(!stat&&/[lbtna]/.test(s[j]||'')){var t='';while(/[lbtna ]/.test(s[j]||''))t+=s[j++];if(/[lbtn]/.test(t)){e.set=true;e.L=t.indexOf('l')>=0;e.B=t.indexOf('b')>=0;e.T=t.indexOf('t')>=0};if(t.indexOf('a')>=0)e.al=true;i=j}}
sty();var j=i;while(s[j]==' ')j++;if(s[j]=='('){var k=s.indexOf(')',j),raw=s.slice(j+1,k<0?s.length:k),cp=scrCompact(raw);arr=(cp||raw.split(',').map(scrPar)).slice(0,4);i=k<0?s.length:k+1}
sty();
if(!stat&&c=='L'){e.set=true;e.L=true}
var L=!stat&&scrLarge(e);if(L){var m=[];arr.forEach(function(x){if(x&&m.length<4&&scrOk(stat,c,x,m.length==1,L))m.push(x)});scrSetPs(e,m)}
else{if(arr[0]&&scrOk(stat,c,arr[0],false,L))e.p1=pPart(arr[0]);if(arr[1]&&scrOk(stat,c,arr[1],true,L))e.p2=pPart(arr[1])}
if(L&&c!='L')scrToL(e);else if(c=='L'&&e.T)scrClock(e,true);
j=i;while(s[j]==' ')j++;if(s[j]=='d'){i=j+1;if(stat&&STOP5[c])e.d=true}out.push(e)}return out}
function scrStr(L,stat){return L.map(function(e){var y=scrSty(e);return e.c+(e.c=='L'?(e.B?'b':'')+(e.T?'t':''):!stat&&!(y.B&&y.T&&!y.L)?((y.L?'l':'')+(y.B?'b':'')+(y.T?'t':'')||'n'):'')+(e.al?'a':'')+(e.p1||e.p2?'('+scrCode(e.p1||scrDef(false,e.c))+scrCode(e.p2)+scrCode(e.p3)+scrCode(e.p4)+')':'')+(e.d?'d':'')}).join('')}
function scrDesc(stat,e){var n=(stat?STAT:SPEED)[e.c]||'?',p=e.p1||scrDef(stat,e.c);
if(stat){if(STOP5[e.c])return 'Top 5 '+p+(e.d?', then ranks 6-10':'')+' (best runs with time)';if(e.c=='4')return 'Runs overview '+p+': average + 5 best';if(e.c=='7')return 'Graph of the '+p+' runs, 5 best numbered'+(SDIST.indexOf(p)>=0?' (starts empty when newly chosen)':'');return n}
if(scrLarge(e)){var a=scrPs(e),t;if(a.length&&scrCount(e)==a.length)t=a.map(scrLName).join(' \u21c4 ');else if(a.length)t=a.join(', ')+', as on font 0';else t=LDEF[e.c]||'10s run \u21c4 10s avg';return (scrBar(e)?'Large + bar: ':'Large: ')+t}
if(e.c=='2')return p+': this run + average of the 5 best';if(e.c=='6')return 'Best '+(e.p1||'2s')+' and best '+(e.p2||'10s')+' side by side';if(e.c=='A'||e.c=='B')return p+': this run + session best'+(e.c=='B'?' + distance':'');return n}
function scrPage(){var box=$('scr');if(!box)return;var D,lists={},dirty=false,last='',sel={},page={},ver=Date.now(),SA={},barCustom=false;
var KEYS=[['speed_screen',false,'Speed screens','While sailing; the magnet or button switches between them.'],
['stat_screen',true,'Stat screens','While you are slower than stat_speed, shown one after another. The pictures are drawn by the logger itself with the values of this session (empty before the first run).'],['gpio12_screen',true,'GPIO12 screens','Shown after each push of the GPIO12 button.']];
function opt(v,t,s){return '<option value="'+v+'"'+(v==s?' selected':'')+'>'+t+'</option>'}
function cur(key){var L=lists[key];if(sel[key]==null||sel[key]>=L.length)sel[key]=0;return sel[key]}
function prev(key,stat){var i=cur(key),e=lists[key][i],pg=e.d?(page[key]||0):0;
var u='/preview?k='+(stat?'stat':'speed')+'&s='+encodeURIComponent(scrStr([e],stat))+(stat?'':'&f='+D.font)+'&p='+pg+'&v='+ver;
return '<div class="spv" style="width:'+(D.pw+18)+'px"><div class="spvh"><b>Screen '+(i+1)+'</b>'+(e.d?'<span class="spg"><button class="'+(pg?'':'on')+'" data-p="0">1-5</button><button class="'+(pg?'on':'')+'" data-p="1">6-10</button></span>':'')+'</div>'+
(function(){var n=!stat&&scrLarge(e)?scrCount(e):1;return '<img class="sprev" width="'+D.pw+'" height="'+D.ph+'" alt="" data-src="'+u+(n>1?'&ph=0" data-n="'+n+'" data-u="'+u+'"':'"')+'>'+(n>1?'<div class="sdesc sph">1 / '+n+' \u00b7 alternates every '+D.pint+' s</div>':'')})()+'<div class="sdesc">'+scrDesc(stat,e)+(!stat&&(e.al||'1789'.indexOf(e.c)>=0)?' \u00b7 Alfa priority':'')+'</div></div>'}
function card(k){var key=k[0],stat=k[1],L=lists[key],max=key=='stat_screen'?D.max[0]:D.max[1],code=scrStr(L,stat),s=cur(key);
var h='<div class="card scard" data-k="'+key+'"><div class="shead">'+tabsHtml()+'<span class="shb">'+(stat?'<button class="sflt'+(SA[key]?' on':'')+'" title="Show all screen types">Filter</button>':'')+'<button class="ti sinfo-b" title="Info">&#9432;</button></span></div><p class="sub sinfo hide">'+k[3]+'</p>';
h+='<div class="scode"><input class="scin" value="'+code+'" maxlength="'+max+'" aria-label="'+key+'" spellcheck="false"><span class="sub'+(code.length>max?' bad':'')+'">'+code.length+'/'+max+'</span></div>';
h+=prev(key,stat)+(stat?'':'<p class="sub" style="margin:0">Rows come one after another (magnet / button, or every speed_screen_time s). Values with \u21c4 alternate on one screen every param_interval s; click \u21c4 to swap two values. </p>')+'<ol class="slist">';
L.forEach(function(e,i){var pars=SPAR.filter(function(p){return scrOk(stat,e.c,p,false)}),tv=stat?stTpl(e.c):e.c,tt=stat&&!SA[key]&&/^T:(top5|graph|runs)$/.test(tv)?tv.slice(2):'',ops;
if(SA[key])ops=Object.keys(stat?STAT:SPEED).map(function(c){return [c,c+' \u00b7 '+(stat&&STOP5[c]?'Top 5 (default '+STOP5[c]+')':(stat?STAT:SPEED)[c])]});
else{ops=stat?STB.slice():SPB.map(function(c){return [c,c+' \u00b7 '+SPEED[c]]});if(!ops.some(function(o){return o[0]==tv}))ops.push([tv,tv+' \u00b7 '+(stat?STAT:SPEED)[tv]])}
h+='<li data-i="'+i+'"'+(i==s?' class="on"':'')+'>';var lg=!stat&&scrLarge(e);
if(!stat){var y=scrSty(e),ab=!lg&&'1789'.indexOf(e.c)>=0,a0=scrPs(e),tg=function(k,on,ti,dis){return '<button type="button" class="stg'+(on?' on':'')+'" data-t="'+k+'" title="'+ti+'"'+(dis?' disabled':'')+'>'+k+'</button>'};
h+='<span class="stgs">'+tg('L',y.L,'Large: large speed, one value in the corner (the values decide what is shown)')+tg('B',y.B,'Bar: progress bar')+tg('T',lg?a0.indexOf('clock')>=0||y.T:y.T,lg?'Time: the clock alternates with the values':'Time: clock above the speed (font 0); off: larger values (font 1)')+tg('A',e.al||ab||(!lg&&e.c=='3'),ab||(!lg&&e.c=='3')?'Alfa: built in on this screen':'Alfa: after a jibe gate / exit and the Alfa result',ab||(!lg&&e.c=='3'))+'</span>'}
if(!lg)h+='<select class="sc">'+ops.filter(function(o){return o[0]!='L'}).map(function(o){return opt(o[0],o[1],SA[key]?e.c:tv)}).join('')+'</select>';
if(tt){var pc=TCODE[tt];h+='<select class="sp" data-t="'+tt+'">'+SPAR.filter(function(p){return scrOk(true,pc,p,false)}).map(function(p){return opt(p,p,e.p1||(tt=='top5'?STOP5[e.c]:'10s'))}).join('')+'</select>'}
else if(lg){var a=scrPs(e);if(e.pend&&a.length&&a.length<4)a=a.concat(['']);
for(var k=0;k<Math.max(1,a.length);k++){if(k)h+='<button type="button" class="sx" data-n="'+k+'" title="Swap these two values (they alternate every '+D.pint+' s in this order)"'+(a[k-1]=='auto'||!a[k]?' disabled':'')+'>\u21c4</button>';
h+='<span class="sfld"><select class="spx" data-n="'+k+'">'+(k==0&&!a[0]?opt('','10s run \u21c4 avg',''):k&&!a[k]?opt('','choose\u2026',''):'')+scrLOpts(a[k]||'',k==0)+'</select>'+(a.length>1?'<button type="button" class="sxx" data-n="'+k+'" title="Remove this value">\u00d7</button>':'')+'</span>'}
if(a.length&&a[a.length-1]&&a.length<4&&a[0]!='auto')h+='<button type="button" class="splus" title="Add an alternating value">+</button>'}
else if(pars.length)h+='<select class="sp">'+opt('','default ('+scrDef(stat,e.c)+')',e.p1)+pars.map(function(p){return opt(p,p,e.p1)}).join('')+'</select>';
if(!stat&&e.c=='6'&&!scrLarge(e))h+='<select class="sp2">'+opt('','default (10s)',e.p2)+pars.map(function(p){return opt(p,p,e.p2)}).join('')+'</select>';
if(stat&&STOP5[e.c])h+='<label class="sd" title="Also ranks 6-10"><input type="checkbox"'+(e.d?' checked':'')+'>6-10</label>';
h+='</li>'});
h+='</ol><div class="sbtns"><button class="btn sadd">+ Add screen</button><button class="button_del srem"'+(L.length<2?' disabled':'')+'>&minus; Remove<span class="n"> screen '+(s+1)+'</span></button><span class="smove"><button class="ti su" title="Move up"'+(s==0?' disabled':'')+'>&#8593;</button><button class="ti sdn" title="Move down"'+(s==L.length-1?' disabled':'')+'>&#8595;</button></span></div>';
if(stat){var g={};L.forEach(function(e){if(e.c=='7'&&SDIST.indexOf(e.p1)>=0)g[e.p1]=1});if(Object.keys(g).length>D.graphs)h+='<p class="swarn">At most '+D.graphs+' graphs of distances or Alfa; the others show 10 s.</p>'}
if(key=='stat_screen')h+='<div class="sopt"><label>Stat_screens_time <input type="number" id="s-time" min="0" max="10" value="'+D.time+'"> s</label><label>stat_speed <input type="number" id="s-sspeed" min="0" max="10" value="'+D.sspeed+'"> m/s</label></div>';
if(key=='speed_screen'){var many=L.length>1,alt=L.some(function(e){return scrLarge(e)&&scrCount(e)>1}),bar=L.some(function(e){return scrBar(e)}),pe=alt?D.pint:0,o='';
// Only what matters for these screens: rotation with 2+ screens, param_interval with alternating values, bar length with a bar.
if(many){if(scrSnap(D,pe))dirty=true;o+='<label>speed_screen_time <select id="s-stime" title="0: only the magnet / button'+(alt?'; otherwise a multiple of param_interval, at least 2 values long':'')+'">'+scrStimes(pe,D.stime).map(function(t){return opt(t,t?t+' s':'0 \u00b7 magnet only',D.stime)}).join('')+'</select></label>'}
if(alt)o+='<label>param_interval <input type="number" id="s-pint" min="0" max="60" value="'+D.pint+'"> s</label>';
if(bar)o+='<label>Bar <select id="s-barp">'+[100,250,500,1852].map(function(m){return opt(m,m==1852?'1 NM (1852 m)':m+' m',D.bar)}).join('')+opt('c','other distance...',[100,250,500,1852].indexOf(D.bar)<0||barCustom?'c':'')+'</select> <input type="number" id="s-bar" min="100" max="10000" value="'+D.bar+'" style="width:5em'+([100,250,500,1852].indexOf(D.bar)<0||barCustom?'':';display:none')+'"></label>';
h+='<div class="sopt">'+o+'<p class="sub">L = large, one value in the corner; B = bar; T = time; A = Alfa priority.'+(code.indexOf('(')>=0?' Between brackets: 1 = 1 s, 2 = 2 s, X = 10 s, T = 30 min, H = 1 h, C = 100 m, Q = 250 m, D = 500 m, N = NM, A = Alfa, K = track, S = distance, R = run distance, G = gate, E = exit, L = line distance, P = track time, O = clock, U = auto; a small letter after it: c = current, r = this run (default), m = session best, a = average top 5, l = 5th of top 5.':'')+(alt?' Values with \u21c4 alternate every param_interval s.':'')+(many?' speed_screen_time &gt; 0: the speed screens rotate automatically and Alfa gets priority; 0: only the magnet / button.':'')+(bar?' The bar fills over this distance; screens 3 (250 m), 7 (500 m), 8 (1 h) and values with a distance or time use their own.':'')+'</p></div>'}
return h+'</div>'}
// Sub pages Speed / Stats (/ GPIO12): the heading becomes a switch, only that list is shown; Save saves all.
var TABS=[['speed_screen','Speed'],['stat_screen','Stats'],['gpio12_screen','GPIO12']],tab='speed_screen';try{tab=localStorage.getItem('scrTab')||tab}catch(x){}
function tabsHtml(){var T=TABS.filter(function(t){return t[0]!='gpio12_screen'||D.gpioOn});if(!T.some(function(t){return t[0]==tab}))tab=T[0][0];
return '<span class="stabs">'+T.map(function(t){return '<button type="button" data-k="'+t[0]+'"'+(t[0]==tab?' class="on"':'')+'>'+t[1]+'</button>'}).join('')+'</span>'}
function bindTabs(){box.querySelectorAll('.stabs button').forEach(function(b){b.onclick=function(){tab=b.dataset.k;try{localStorage.setItem('scrTab',tab)}catch(x){}draw();window.scrollTo(0,0)}})}
function draw(){var h='';KEYS.forEach(function(k){if(k[0]==tab&&(k[0]!='gpio12_screen'||D.gpioOn))h+=card(k)});
h+='<div class="ssave"><button class="btn" id="s-save">Save</button><span id="s-msg" class="sub">'+(dirty?'Not saved yet':last)+'</span></div>';box.innerHTML=h;bindTabs();
var sv=box.querySelector('.ssave');document.body.classList.add('scrpg');if(sv&&window.ResizeObserver)new ResizeObserver(function(){document.documentElement.style.setProperty('--svw',(sv.offsetWidth+20)+'px')}).observe(sv);
box.querySelectorAll('.scard').forEach(function(c){var key=c.dataset.k,stat=key!='speed_screen',L=lists[key];
function ch(){dirty=true;draw()}
var sf=c.querySelector('.sflt');if(sf)sf.onclick=function(){SA[key]=!SA[key];draw()};
c.querySelector('.sinfo-b').onclick=function(){c.querySelector('.sinfo').classList.toggle('hide')};
c.querySelectorAll('.spg button').forEach(function(b){b.onclick=function(){page[key]=+b.dataset.p;draw()}});
c.querySelectorAll('li').forEach(function(li){var i=+li.dataset.i,e=L[i];
li.addEventListener('click',function(ev){var t=ev.target.tagName;if(t=='SELECT'||t=='INPUT'||t=='OPTION'||t=='LABEL'||sel[key]==i)return;sel[key]=i;page[key]=0;draw()});
li.addEventListener('change',function(){sel[key]=i},true);
var sc=li.querySelector('.sc');if(sc)sc.onchange=function(){var v=this.value;
if(v.indexOf('T:')==0){var t=v.slice(2),pp=e.p1||STOP5[e.c]||'';if(t=='top5')setTop5(e,pp||'10s');else if(t=='dash'){e.c='6';e.p1=''}else{e.c=TCODE[t];e.p1=scrOk(true,e.c,pp,false)?(pp=='10s'?'':pp):''}}
else e.c=v;
var L=!stat&&scrLarge(e);if(!scrOk(stat,e.c,e.p1,false,L))e.p1='';if(!scrOk(stat,e.c,e.p2,true,L))e.p2='';if(!L)e.p3=e.p4='';if(!(stat&&STOP5[e.c]))e.d=false;ch()};
var p=li.querySelector('.sp');if(p)p.onchange=function(){var v=this.value,t=this.dataset.t;if(t=='top5')setTop5(e,v);else if(t)e.p1=v=='10s'?'':v;else e.p1=v;ch()};var p2=li.querySelector('.sp2');if(p2)p2.onchange=function(){e.p2=this.value;ch()};
function setPs(a){scrSetPs(e,a.filter(Boolean));ch()}
li.querySelectorAll('.spx').forEach(function(x){x.onchange=function(){var a=scrPs(e),k=+this.dataset.n;if(this.value){if(k<a.length)a[k]=this.value;else a.push(this.value)}else a.splice(k,1);e.pend=false;setPs(a)}});
li.querySelectorAll('.sxx').forEach(function(x){x.onclick=function(){var a=scrPs(e),k=+this.dataset.n;if(k<a.length)a.splice(k,1);else e.pend=false;setPs(a)}});
li.querySelectorAll('.sx').forEach(function(x){x.onclick=function(){var a=scrPs(e),k=+this.dataset.n;if(k<a.length&&a[k-1]!='auto'){var t=a[k-1];a[k-1]=a[k];a[k]=t;setPs(a)}}});
var pl=li.querySelector('.splus');if(pl)pl.onclick=function(){e.pend=true;sel[key]=i;draw()};
li.querySelectorAll('.stg').forEach(function(x){x.onclick=function(){var y=scrSty(e),k=this.dataset.t,a=scrPs(e);if(k=='A'){e.al=!e.al;ch();return}
if(k=='L'){if(y.L)scrToN(e);else scrToL(e);ch();return}
e.set=true;e.L=y.L;e.B=y.B;e.T=y.T;
if(k=='B')e.B=!e.B;
else if(k=='T'){if(!e.L)e.T=!e.T;else scrClock(e,a.indexOf('clock')<0)}
ch()}});
var d=li.querySelector('.sd input');if(d)d.onchange=function(){e.d=this.checked;page[key]=this.checked?1:0;ch()}});
var s=cur(key);
c.querySelector('.sadd').onclick=function(){var ne={c:stat?'9':'2',p1:'',p2:'',p3:'',p4:'',d:false,set:false,L:false,B:false,T:false,al:false};if(!stat&&scrLarge(ne))scrToL(ne);L.push(ne);sel[key]=L.length-1;page[key]=0;ch()};
c.querySelector('.srem').onclick=function(){if(L.length>1){L.splice(s,1);sel[key]=Math.min(s,L.length-1);ch()}};
c.querySelector('.su').onclick=function(){if(s>0){L.splice(s-1,0,L.splice(s,1)[0]);sel[key]=s-1;ch()}};
c.querySelector('.sdn').onclick=function(){if(s<L.length-1){L.splice(s+1,0,L.splice(s,1)[0]);sel[key]=s+1;ch()}};
c.querySelector('.scin').onchange=function(){var n=scrParse(this.value,stat);if(n.length){lists[key]=n;sel[key]=0;ch()}else draw()}});
var bp=$('s-barp');if(bp)bp.onchange=function(){if(this.value=='c'){barCustom=true}else{barCustom=false;D.bar=+this.value}dirty=true;draw()};
['s-time','s-sspeed','s-font','s-bar','s-stime','s-pint'].forEach(function(id){var x=$(id);if(x)x.onchange=function(){D[{'s-time':'time','s-sspeed':'sspeed','s-font':'font','s-bar':'bar','s-stime':'stime','s-pint':'pint'}[id]]=+this.value;dirty=true;if(id=='s-font'||id=='s-stime'||id=='s-pint')draw();else $('s-msg').textContent='Not saved yet'}});
// Previews one after another: the logger draws them one at a time (a busy logger answers 503),
// speed screen first, then the stat screens, then the other alternating values; retry twice.
clearInterval(window.scrTmr);var seq=window.scrSeq=(window.scrSeq||0)+1,imgs=[].slice.call(box.querySelectorAll('img.sprev[data-src]')),cyc=box.querySelector('img.sprev[data-n]');
function ld(img,src,done,tries){if(seq!=window.scrSeq)return;var t=new Image();t.onload=function(){if(seq!=window.scrSeq)return;if(img)img.src=src;done(true)};t.onerror=function(){if(seq!=window.scrSeq)return;if((tries||0)<2)setTimeout(function(){ld(img,src,done,(tries||0)+1)},700);else{if(img)img.alt='Preview not available';done(false)}};t.src=src}
(function next(i){if(i<imgs.length){ld(imgs[i],imgs[i].dataset.src,function(){next(i+1)});return}if(!cyc)return;var nn=+cyc.dataset.n,pre=[cyc.dataset.src];
(function more(k){if(k<nn){var u2=cyc.dataset.u+'&ph='+k;ld(null,u2,function(ok){if(ok)pre[k]=u2;more(k+1)});return}
var ph=0;window.scrTmr=setInterval(function(){ph=(ph+1)%nn;if(pre[ph])cyc.src=pre[ph];var t=cyc.parentNode.querySelector('.sph');if(t)t.textContent=(ph+1)+' / '+nn+' \u00b7 alternates every '+D.pint+' s'},Math.max(1,D.pint||2)*1000)})(1)})(0);
$('s-save').onclick=function(){var f=new URLSearchParams();f.set('stat',scrStr(lists.stat_screen,true));f.set('speed',scrStr(lists.speed_screen,false));if(D.gpioOn)f.set('gpio',scrStr(lists.gpio12_screen,true));
f.set('time',D.time);f.set('sspeed',D.sspeed);f.set('font',D.font);f.set('stime',D.stime);f.set('pint',D.pint);f.set('bar',D.bar);var m=$('s-msg');m.textContent='Saving...';
fetch('/screens',{method:'POST',body:f}).then(function(r){return r.json()}).then(function(j){m.textContent=j.msg;m.className=j.ok?'ok':'bad';if(j.ok){dirty=false;last=j.msg;setTimeout(load,800)}}).catch(function(){m.textContent='No answer from the logger';m.className='bad'})}}
function load(){ver=Date.now();fetch('/screens.json',{cache:'no-store'}).then(function(r){return r.json()}).then(function(j){D=j;SCRD=j;lists.stat_screen=scrParse(j.stat,true);lists.speed_screen=scrParse(j.speed,false);lists.gpio12_screen=scrParse(j.gpio,true);
lists.speed_screen.forEach(function(e){var y=scrSty(e);e.set=true;e.L=y.L;e.B=y.B;e.T=y.T});if(D.font){D.font=0;dirty=true;last='Converted from speed_large_font, not saved yet'}draw()}).catch(function(x){console.log(x&&x.stack);box.innerHTML='<p class="bad">Could not read the settings.</p>'})}
window.addEventListener('beforeunload',function(ev){if(dirty){ev.preventDefault();ev.returnValue=''}});load()}
window.addEventListener('DOMContentLoaded',function(){if($('scr'))scrPage()});
)====="
#endif
;

//Config Part
const char html_config_header[] PROGMEM = R"=====(
<FORM action='/configupload' method='post'>
    <table id='esplogger' class='cfg'>
        <tr>
            <th>Name <button type='button' id='toggleBtn' class='nerd' onclick='toggleMenu()' title='Show / hide the GPS nerd settings'><svg viewBox="0 0 24 24"><path d="M3 6h10v2H3zm14 0h4v2h-4zm-2-2h2v6h-2zM3 16h4v2H3zm8 0h10v2H11zm-2-2h2v6H9z"/></svg></button></th>
            <th>Value</th>
            <th>Info</th>
        </tr>
  )=====";
//Returns a value as a quoted, HTML-escaped attribute value: value=attr(x) -> value="x".
//Without quotes a value is cut at the first space (e.g. wlan password "my pass" -> "my"),
//and a " or < in the value breaks the page (see issue #12).
String attr(const String& s){
  String r = s;
  r.replace("&", "&amp;");  //first, otherwise the other replacements get escaped twice
  r.replace("\"", "&quot;");
  r.replace("'", "&#39;");
  r.replace("<", "&lt;");
  r.replace(">", "&gt;");
  return "\"" + r + "\"";
}
void Drop_down_menu(int config_item,int value,String drop_text,String& webpage){
  webpage += "<option value='";
  webpage += String(value);
  if(config_item == value) webpage +="' selected>";else  webpage +="'>";
  webpage +=drop_text;
  webpage +="</option>\n"; 
  }
void Drop_down_menu(float config_item,float value,String drop_text,String& webpage){
  webpage += "<option value='";
  webpage += String(value);
  if(abs(config_item-value)<0.1) webpage +="' selected>";else  webpage +="'>";//check if float diff < 0.1 !!!
  webpage +=drop_text;
  webpage +="</option>\n"; 
  }  
//configfill the current config Info
void html_config(String& webpage){
    // 1. De knop met een ID en een standaard groene achtergrondkleur
  //ssid1
  webpage += "<tr>\n<td>ssid</td><td>\n";
  webpage += "<input size='21' type='text' required name='ssid' value="+attr(config.ssid)+">\n";//input size 20->30 if SSID name exceeds input size, full name is not visible
  webpage += "</td><td>ssid: the name of the wlan where the esp-logger should connect to</td>\n</tr>\n";
  //password (not required: open wlan without password is possible)
  webpage += "<tr>\n<td>password</td><td>\n";
  webpage += "<input size='20' type='text' name='password' value="+attr(config.password)+">\n";
  webpage += "</td><td>password: the password of the wlan where the esp-logger should connect to</td>\n</tr>\n";
  //ssid2 (optional)
  webpage += "<tr>\n<td>ssid2</td><td>\n";
  webpage += "<input size='21' type='text' name='ssid2' value="+attr(config.ssid2)+">\n";//input size 20->30 if SSID name exceeds input size, full name is not visible
  webpage += "</td><td>ssid2: wlan2, usefull for connection to your smartphone hotspot ! (optional)</td>\n</tr>\n";
   //password2 (optional)
  webpage += "<tr>\n<td>password2</td><td>\n";
  webpage += "<input size='20' type='text' name='password2' value="+attr(config.password2)+">\n";
  webpage += "</td><td>password2: the password of the wlan2 where the esp-logger should connect to (optional)</td>\n</tr>\n";
  #ifdef AUTO_UPLOAD_SPEEDSURF
   // apiKey for speedsurf.app (optional, not everybody uses speedsurf.app)
  webpage += "<tr>\n<td>apiKey</td><td>\n";
  // We gebruiken de macro 'MAX_API_KEY_LENGTH' dynamisch voor de grootte van de inputbox
  webpage += "<input size='" + String(MAX_API_KEY_LENGTH) + "' type='text' name='apiKeyShort' value=" + attr(apiKeyShort) + ">\n";
  webpage += "</td><td>apiKey: paste the full API key from speedsurf.app (Settings &gt; Devices) for auto-upload of your .gpy files. After saving, only the first 20 characters are shown</td>\n</tr>\n"; 
  // name new  .gpy files $.gpy  so auto-upload is activated
  webpage += "<tr><td>auto_upload</td><td>\n<select id='auto_upload' name='auto_upload'>\n";
  if(config.auto_upload_speedsurf == 1) webpage += "<option value='1' selected>AUTO UPLOAD ON</option>\n"; else webpage += "<option value='1'>AUTO UPLOAD ON</option>\n";
  if(config.auto_upload_speedsurf == 0) webpage += "<option value='0' selected>AUTO UPLOAD OFF</option>\n"; else webpage += "<option value='0'>AUTO UPLOAD OFF</option>\n";
  webpage += "</select>\n</td><td>auto upload to speedsurf.app : new files get the extension $.gpy for auto upload. After succesfull upload, they are renamed to .gpy ! </td>\n</tr>\n";  
  #endif
    //speed_screen
  webpage += "<tr>\n<td>speed_screen</td><td>\n";
  webpage += "<input size='30' maxlength='64' type='text' required name='speed_screen' value="+attr(config.speed_screen)+">\n";
  webpage += "</td><td>Speed_screens choice :  1=Auto switching between Run, Alfa & NM, 2=Run & NM, 3=Alfa, 4=NM, 5= Total distance, 6= 2s/10s, 7= Auto switching between Alfa & 500m, 8= Auto switching between Alfa & 1h, 9= Alfa, 1h, and good run. If more then 1 digit, toggle between separat digits : 841 toggle between 1,4 and 8 !<br>Optional parameter between brackets for screens 2, 6, A and B: 2(500m) = 500 m run / average, 6(500m,NM) = best 500 m / best NM, A(10s) = 10 s this run / session. Parameters: 1s 2s 10s 30m 1h 100m 250m 500m NM Alfa.<br>Template letters after the screen: l = large, b = bar, t = time (normal: font 0, without t font 1; large: the clock alternates), n = normal without bar/time, a = Alfa priority. Font 0 = bt, font 1 = b. Parameters compact, one character each: 1 2 X(10s) T(30min) H(1h) C(100m) Q(250m) D(500m) N(NM) A(Alfa) K(track) S(distance) R(run distance) G(gate) E(exit) L(line) P(track time) O(clock), optionally followed by c(current) r(run) m(max) a(avg) l(5th of top 5). Two parameters alternate. Example: 1b6l(2rXm)7b(DrDa). Max 64 characters." SCREENS_TAB_HINT "</td>\n</tr>\n";  
  //speed_large_font: only the default of speed screens without letters (set per screen with L/B/T)
  webpage += "<input type='hidden' name='speed_large_font' value='"+String(config.speed_large_font)+"'>\n";
  //speed_screen_time + param_interval
  webpage += "<tr>\n<td>speed_screen_time</td><td>\n";
  webpage += "<input size='8' type='number' required name='speed_screen_time' min='0' max='600' value="+String(config.speed_screen_time)+" step='1'>\n";
  webpage += "</td><td>speed_screen_time: s until the next speed screen, 0 = only by magnet / button. While rotating, Alfa has priority.</td>\n</tr>\n";
  webpage += "<tr>\n<td>param_interval</td><td>\n";
  webpage += "<input size='8' type='number' required name='param_interval' min='0' max='60' value="+String(config.param_interval)+" step='1'>\n";
  webpage += "</td><td>param_interval: s between two alternating parameters of a large speed screen, 0 = only the first.</td>\n</tr>\n";
  //bar_length
  webpage += "<tr>\n<td>bar_length</td><td>\n";
  webpage += "<input size='8' type='number' required name='bar_length' min='100' max='10000' value="+String(config.bar_length)+" step='1'>\n";
  webpage += "</td><td>bar_length: Default length = 1852 m for 100% bar (=Nautical mile)</td>\n</tr>\n";
  //stat_screen
  webpage += "<tr>\n<td>stat_screen</td><td>\n";
  webpage += "<input size='30' maxlength='64' type='text' required name='stat_screen' value="+attr(config.stat_screen)+">\n";
  webpage += "</td><td>Stat_screens choice : every character shows the according stat_screen after each other.<br>Optional parameter between brackets: top 5 (5 8 9 A F G) any parameter, 9(500m) = top 5 500 m; 4(2s) = runs overview 2 s; 7(500m) = graph 500 m (1s 2s 10s 100m 250m 500m NM Alfa; max 3 distance/Alfa graphs). A lowercase d after a top 5 adds ranks 6-10: 9(Trk)d. Parameters: 1s 2s 10s 30m 1h 100m 250m 500m NM Alfa Trk, or compact 1 2 X T H C Q D N A K (9(D)d = top 5 500 m with 6-10). Max 64 characters." SCREENS_TAB_HINT "</td>\n</tr>\n";  
  
  //Stat_screens_time
  webpage += "<tr>\n<td>Stat_screens_time</td><td>\n";
  webpage += "<input size='8' type='number' required name='Stat_screens_time' min='0' max='10' value="+String(config.Stat_screens_time)+" step='1'>\n";
  webpage += "</td><td>The time between toggle the different stat screens. If set to 0, stat screens can be toggled with short push ON/OFF GPIO39</td>\n</tr>\n";
  //Stat_speed
  webpage += "<tr>\n<td>stat_speed</td><td>\n";
  webpage += "<input size='8' type='number' required name='stat_speed' min='0' max='10' value="+String(config.stat_speed)+" step='1'>\n";
  webpage += "</td><td>If the actual speed(in m/s) is less then this stat_speed, stat_screens are active</td>\n</tr>\n";
   //Start_logging_speed
  webpage += "<tr>\n<td>start_logging_speed</td><td>\n";
  webpage += "<input size='8' type='number' required name='start_logging_speed' min='0' max='10' value="+String(config.start_logging_speed)+" step='1'>\n";
  webpage += "</td><td>If the actual speed(in m/s) exceed this start_logging_speed, then the log is started</td>\n</tr>\n"; 
  //GPIO12_screens
  #ifdef GPIO12_ACTIF
  webpage += "<tr>\n<td>gpio12_screen</td><td>\n";
  webpage += "<input size='9' type='text' required name='gpio12_screen' value="+attr(config.gpio12_screen)+">\n";//input size 9
  webpage += "</td><td>gpio12_screens choice : Every digit shows the according GPIO_screen after each push. Screen 4 = s10 runs, screen 5 = alfa's.</td>\n</tr>\n";  
  #endif
  //Board_Logo
  webpage += "<tr>\n<td>Board_Logo</td><td>\n<select id='Board_Logo' name='Board_Logo'>";
  Drop_down_menu(config.Board_Logo,0,"No logo",webpage);
  Drop_down_menu(config.Board_Logo,1,"Starboard",webpage);
  Drop_down_menu(config.Board_Logo,2,"Fanatic",webpage);
  Drop_down_menu(config.Board_Logo,3,"JP",webpage);
  Drop_down_menu(config.Board_Logo,4,"Nove Nove",webpage);
  Drop_down_menu(config.Board_Logo,5,"Mistral",webpage);
  Drop_down_menu(config.Board_Logo,6,"Goya",webpage);
  Drop_down_menu(config.Board_Logo,7,"Patrik",webpage);
  Drop_down_menu(config.Board_Logo,8,"Severne",webpage);
  Drop_down_menu(config.Board_Logo,9,"Tabou",webpage);
  Drop_down_menu(config.Board_Logo,10,"F2",webpage);
  Drop_down_menu(config.Board_Logo,11,"Schweighofer",webpage);
  Drop_down_menu(config.Board_Logo,12,"Thommen",webpage);
  Drop_down_menu(config.Board_Logo,13,"Bic",webpage);
  Drop_down_menu(config.Board_Logo,14,"Carbon Art",webpage);
  Drop_down_menu(config.Board_Logo,15,"Future Fly",webpage);
  Drop_down_menu(config.Board_Logo,16,"One Hundred",webpage);
  Drop_down_menu(config.Board_Logo,17,"FMX",webpage);
  Drop_down_menu(config.Board_Logo,18,"Phantom",webpage);
  Drop_down_menu(config.Board_Logo,19,"F4 Foil",webpage);
  Drop_down_menu(config.Board_Logo,20,"Lisa",webpage);
  Drop_down_menu(config.Board_Logo,21,"SD card (Logo1.bin)",webpage);
  webpage += "</select>\n</td><td>Board_Logo :  See the logos on <a href='https://www.seabreeze.com.au/img/photos/windsurfing/19565287.jpg' target='_blank'>this Link</a></td>\n</tr>\n";
  //Sail_Logo Drop down menu
  webpage += "<tr>\n<td>Sail_Logo</td><td>\n<select id='Sail_Logo' name='Sail_Logo'>";
  Drop_down_menu(config.Sail_Logo,0,"No logo",webpage);
  Drop_down_menu(config.Sail_Logo,1,"GA-Sails",webpage);
  Drop_down_menu(config.Sail_Logo,2,"Duotone",webpage);
  Drop_down_menu(config.Sail_Logo,3,"Neil Pryde NP",webpage);
  Drop_down_menu(config.Sail_Logo,4,"Neil Pryde O",webpage);
  Drop_down_menu(config.Sail_Logo,5,"Loft Sails",webpage);
  Drop_down_menu(config.Sail_Logo,6,"Gun",webpage);
  Drop_down_menu(config.Sail_Logo,7,"Point 7",webpage);
  Drop_down_menu(config.Sail_Logo,8,"Simmer",webpage);
  Drop_down_menu(config.Sail_Logo,9,"Naish",webpage);
  Drop_down_menu(config.Sail_Logo,10,"Severne",webpage);
  Drop_down_menu(config.Sail_Logo,11,"S2 Maui",webpage);
  Drop_down_menu(config.Sail_Logo,12,"North Sails",webpage);
  Drop_down_menu(config.Sail_Logo,13,"Challenger Sails",webpage);
  Drop_down_menu(config.Sail_Logo,14,"Phantom",webpage);
  Drop_down_menu(config.Sail_Logo,15,"Patrik",webpage);
  Drop_down_menu(config.Sail_Logo,16,"Lisa V",webpage);
  Drop_down_menu(config.Sail_Logo,17,"SD card (Logo2.bin)",webpage);
  webpage += "</select>\n</td><td>Sail_Logo :  See the logos on <a href='https://www.seabreeze.com.au/img/photos/windsurfing/19565287.jpg' target='_blank'>this Link</a></td>\n</tr>\n";
  //sleep_off_screen
  webpage += "<tr>\n<td>sleep_off_screen</td><td>\n";
  webpage += "<input size='8' type='number' required name='sleep_off_screen' min='0' max='1000' value="+String(config.sleep_off_screen)+" step='1'>\n";
  webpage += "</td><td>Choice for switch_off (first digit 0 or 1) and sleep_screen (second digit 0 or 1): </td>\n</tr>\n";
  
  // 2. Het uitklapbare gedeelte (start ingeklapt)
  webpage += "<tbody id='extra_instellingen' style='display:none;'>\n";
#ifndef FIXED_DISPLAY_TYPE  //2.13" bin: all 2.13" types, choose here
  //display
  webpage += "<tr><td>display</td><td>\n<select id='display' name='display'>\n";
  Drop_down_menu(config.display,DISPLAY_213_BN,"2.13 inch BN (DEPG0213BN)",webpage);
  Drop_down_menu(config.display,DISPLAY_213_B74,"2.13 inch B74 (GDEM0213B74)",webpage);
  Drop_down_menu(config.display,DISPLAY_213_B73,"2.13 inch B73 (GDEH0213B73)",webpage);
  Drop_down_menu(config.display,DISPLAY_213_B72,"2.13 inch B72 (GDE0213B72)",webpage);
  Drop_down_menu(config.display,DISPLAY_213_B1,"2.13 inch B1 (GDE0213B1, oldest T5)",webpage);
  webpage += "</select>\n</td><td>display: the e-paper type of your logger (printed on the flex cable of the screen). Used from the next screen update and remembered at the next start. A wrong type gives an empty or garbled screen; the logger keeps working, choose another type here.</td>\n</tr>\n";
#endif
  //footer_battery, footer_storage
  webpage += "<tr><td>footer_battery</td><td>\n<select id='footer_battery' name='footer_battery'>\n";
  Drop_down_menu(config.footer_battery,0,"Percentage (100%)",webpage);
  Drop_down_menu(config.footer_battery,1,"Voltage (4.1V)",webpage);
  webpage += "</select>\n</td><td>footer_battery: battery in the footer of the screens as a percentage (default) or as voltage.</td>\n</tr>\n";
  webpage += "<tr><td>footer_storage</td><td>\n<select id='footer_storage' name='footer_storage'>\n";
  Drop_down_menu(config.footer_storage,0,"Hours of logging left (24h)",webpage);
  Drop_down_menu(config.footer_storage,1,"Free space (29.3GB)",webpage);
  webpage += "</select>\n</td><td>footer_storage: storage in the footer of the screens as hours of logging left (default) or as free space (999kB, 123MB, 1.84GB, 29.3GB, 128GB).</td>\n</tr>\n";
  //cal_bat
  webpage += "<tr>\n<td>cal_bat</td><td>\n";
  webpage += "<input size='4' type='number' required name='cal_bat' min='1.6' max='1.89' value="+String(RTC_calibration_bat)+" step='0.01'>\n";
  webpage += "</td><td>cal_bat: is the calibration <br> of the battery voltage measurement (1.6-1.89).</td>\n</tr>\n"; 
  //shutdown_voltage
  webpage += "<tr>\n<td>shutdown_voltage</td><td>\n";
  webpage += "<input size='4' type='number' required name='shutdown_voltage' min='0' max='3.5' value="+String(config.shutdown_voltage)+" step='0.01'>\n";
  webpage += "</td><td>shutdown_voltage : shutdown if lipo voltage is lower then this value.<br> Set to 0 if you want to force a power cycle !!</td>\n</tr>\n"; 
 //cal_speed 
  webpage += "<tr><td>cal_speed</td><td>\n<select id='cal_speed' name='cal_speed' type='number'>\n";
  if(config.cal_speed >=2) webpage += "<option value='3.60' selected>3.6 km/h</option>\n"; else webpage += "<option value=3.60>3.6 km/h</option>\n";
  if(config.cal_speed <2) webpage += "<option value='1.9438' selected>1.9438 knots</option>\n"; else webpage += "<option value=1.9438>1.9438 knots</option>\n";
  webpage += "</select>\n</td><td>cal_speed: is for the conversion from gps unit m/s to km/h (3.6)or knots (1.9438).</td>\n</tr>\n";
  //Archive_days
  webpage += "<tr>\n<td>archive_days</td><td>\n";
  webpage += "<input size='8' type='number' required name='archive_days' min='0' max='1000' value="+String(config.archive_days)+" step='1'>\n";
  webpage += "</td><td>If the files on the sd are older then archive_days, they can be moved to the Archive directory with \"Archive Files\"</td>\n</tr>\n";
  //Auto detect gps bd rate and type
  webpage += "<tr>\n<td>GPS_Type</td><td>\n<select id='GPS_Type' name='GPS_Type'>";
  Drop_down_menu(config.ublox_type,255,"AUTO_DETECT @ Boot",webpage);
  Drop_down_menu(config.ublox_type,M8_9600BD,"M8@9600BD",webpage);
  Drop_down_menu(config.ublox_type,M8_38400BD,"M8@38400BD",webpage);
  Drop_down_menu(config.ublox_type,M8_115200BD,"M8@115200BD",webpage);
  Drop_down_menu(config.ublox_type,M9_9600BD,"M9@9600BD",webpage);
  Drop_down_menu(config.ublox_type,M9_38400BD,"M9@38400BD",webpage);
  Drop_down_menu(config.ublox_type,M9_115200BD,"M9@115200BD",webpage);
  Drop_down_menu(config.ublox_type,M10_9600BD,"M10@9600BD",webpage);
  Drop_down_menu(config.ublox_type,M10_38400BD,"M10@38400BD",webpage);
  Drop_down_menu(config.ublox_type,M10_115200BD,"M10@115200BD",webpage);
  webpage += "</select>\n</td><td>GPS type : If auto detect ON, the type of GPS will be identified when booting. If a M10 gps, you can select high navigation rate.<br>This is irreversible !!</td>\n</tr>\n";
  //Set M10 to high nav rate
  if((config.ublox_type==M10_9600BD)|(config.ublox_type==M10_38400BD)|(config.ublox_type==M10_115200BD)){
    webpage += "<tr>\n<td>M10_high_nav</td><td>\n<select id='M10_high_nav' name='M10_high_nav'>";
    if(config.M10_high_nav==M10_DEFAULT_NAV) {
        Drop_down_menu(config.M10_high_nav,M10_DEFAULT_NAV,"M10 default nav",webpage);
        Drop_down_menu(config.M10_high_nav,SET_M10_HIGH_NAV,"set M10 to high nav rate",webpage);
        }
    if(config.M10_high_nav==M10_HIGH_NAV_RATE) Drop_down_menu(config.M10_high_nav,M10_HIGH_NAV_RATE,"M10 high nav rate",webpage);
    webpage += "</select>\n</td><td>If a M10 gps, you can select high navigation rate.<br>Battery last about 10% shorter. This is irreversible !!</td>\n</tr>\n";
    }
  //sample_rate
  webpage += "<tr>\n<td>sample_rate(Hz)</td><td>\n<select id='sample_rate' name='sample_rate'>";
  Drop_down_menu(config.sample_rate,1,"1 Hz",webpage);
  Drop_down_menu(config.sample_rate,2,"2 Hz",webpage);
  Drop_down_menu(config.sample_rate,4,"4 Hz",webpage);
  Drop_down_menu(config.sample_rate,5,"5 Hz",webpage);
  Drop_down_menu(config.sample_rate,8,"8 Hz",webpage);
  Drop_down_menu(config.sample_rate,10,"10 Hz",webpage);
  int ublox_type =0;
  if((config.ublox_type == M10_9600BD)|(config.ublox_type == M10_38400BD)|(config.ublox_type == M10_115200BD))ublox_type=3;
  if((config.ublox_type == M9_9600BD)|(config.ublox_type == M9_38400BD)|(config.ublox_type == M9_115200BD)|(config.M10_high_nav==M10_HIGH_NAV_RATE)) ublox_type=2;
  if((ublox_type==2)|((config.gnss==1)&(ublox_type==3))){
    //Drop_down_menu(config.sample_rate,15,"15 Hz",webpage);
    Drop_down_menu(config.sample_rate,20,"20 Hz",webpage);
    }
  webpage += "</select>\n</td><td>sample_rate: can be 1,2,4,5,8,10 (M8,M9,M10) 15Hz,20Hz (only M9/M10 High nav rate !). The higher, the more accurate, but also the larger the files become!<br> One UBX NavPVT message is 100byte, so at 1Hz this gives a file of 360kb/hour, at 10Hz 3.6Mb/hour!<br>For the M10, max. sample-rate depends on GNSS settings ! 4 GNSS : max  4 Hz, 3 GNSS : max 5 Hz, 2 GNSS : max 10 Hz !</td>\n</tr>\n";
  //cpu_freq
  webpage += "<tr>\n<td>CPU freq(MHz)</td><td>\n<select id='CPU_freq' name='CPU_freq'>";
  //Drop_down_menu(config.cpu_freq,40,"40 MHz",webpage);//SD_MMC.h heeft minstens 80 MHz nodig !!!
  Drop_down_menu(config.cpu_freq,80,"80 MHz",webpage);
  Drop_down_menu(config.cpu_freq,160,"160 MHz",webpage);
  Drop_down_menu(config.cpu_freq,240,"240 MHz",webpage);
  webpage += "</select>\n</td><td>CPU freq: can be 80 MHz (5 Hz, 10 Hz),160 MHz(20hz) or 240 MHz. Longest battery live @ 80 Mhz ! 20 Hz (M9) needs possible 240 MHz. </td>\n</tr>\n";
  //gnss
  webpage += "<tr><td>gnss</td><td>\n<select id='gnss' name='gnss'>\n";
  if((config.ublox_type == M8_9600BD)|(config.ublox_type == M8_38400BD)|(config.ublox_type == M8_115200BD)){
      Drop_down_menu(config.gnss,0,"GPS + BEIDOU",webpage);
      }
  else{ 
      Drop_down_menu(config.gnss,1,"GPS + GALILEO",webpage);     
      }
  Drop_down_menu(config.gnss,2,"GPS + GLONASS",webpage);
  Drop_down_menu(config.gnss,3,"GPS + GLONASS + GALILEO",webpage);
  Drop_down_menu(config.gnss,4,"GPS + GALILEO + BEIDOU_B1C",webpage);      
  if((config.ublox_type == M9_9600BD)|(config.ublox_type == M9_38400BD)|(config.ublox_type == M9_115200BD)|(config.ublox_type == M10_9600BD)|(config.ublox_type == M10_38400BD)|(config.ublox_type == M10_115200BD)){
    Drop_down_menu(config.gnss,5,"GPS + GLONASS + GALILEO + BEIDOU",webpage);
    }   
  webpage += "</select>\n</td><td>gnss choice, for the M10, 3 or 4 gnss simultanous limits the sample rate ! :<br> M8 (ROM version 2.01) : max 2 GNSS (GPS + GLONASS)<br> M8 (ROM version 3.01) : max 3 GNSS (GPS + GLONASS + GALILEO)<br> M9 : max 4 GNSS (GPS + GLONASS + GALILEO + BEIDOU)<br> M10: max 4 GNSS  (GPS + GLONASS + GALILEO + BEIDOU), but depends on sample-rate !</td>\n</tr>\n";
  //logUBX nav-sat message@rate/10, NAV DOP and NAV COP every message, bit 0=NAV DOP, bit 1 = NAV COV, bit 2 = NAV SAT
  webpage += "<tr><td>logUBX_nav_set</td><td>\n<select id='logUBX_nav_set' name='logUBX_nav_set'>\n";
  Drop_down_menu(config.logUBX_nav_set,7,"LOG UBX NAV SAT, NAV DOP, NAV COV ON",webpage); //0b111 = 7
  Drop_down_menu(config.logUBX_nav_set,3,"LOG UBX NAV DOP + UBX NAV COV ON",webpage); //0b011 = 3
  Drop_down_menu(config.logUBX_nav_set,2,"LOG UBX NAV DOP ON",webpage); //0b010 = 2
  Drop_down_menu(config.logUBX_nav_set,4,"LOG UBX NAV SAT ON",webpage);// 0b100 = 4
  Drop_down_menu(config.logUBX_nav_set,0,"LOG UBX NAV SAT/DOP/COV OFF",webpage);
  webpage += "</select>\n</td><td>logUBX_nav_set: To save the GPS NAV SAT/ NAV DOP / NAV COP data in ubx format. For every 10 nav_pvt messages, 1 nav_sat message is saved. This can be used to evaluate the signal quality of your gps (ucenter). Only active if logUBX is ON and rate<10 Hz !!.</td>\n</tr>\n";  
  //max_Svs
  webpage += "<tr>\n<td>max Satellites in nav</td><td>\n";
  webpage += "<input size='2' type='number' required name='max_Svs' min='10' max='32' value="+String(config.max_Svs)+" step='1'>\n";
  webpage += "</td><td>max_Svs: Default max of 32 satellites in nav solution M10</td>\n</tr>\n";
  //M10_min_elevation
  webpage += "<tr>\n<td>minimal elevation Satellites</td><td>\n";
  webpage += "<input size='2' type='number' required name='M10_min_elevation' min='0' max='15' value="+String(config.M10_min_elevation)+" step='1'>\n";
  webpage += "</td><td>M10 : minimal elevation Satellites above horizon, default 5 degree</td>\n</tr>\n";
  /*M10_full power
  webpage += "<tr><td>M10_full_power</td><td>\n<select id='M10_full_power' name='M10_full_power'>\n";
  Drop_down_menu(config.M10_full_power,1,"M10 Full Power On",webpage);
  Drop_down_menu(config.M10_full_power,0,"M10 Full Power Off",webpage);
  webpage += "</select>\n</td><td>Default setting is M10 balanced power, M10 full power can optimize reception (testfase)</td>\n</tr>\n"; 
  */
  //dynamic_model
  webpage += "<tr><td>dynamic_model</td><td>\n<select id='dynamic_model' name='dynamic_model'>\n";
  if(config.dynamic_model == 0) webpage += "<option value='0' selected>portable</option>\n"; else webpage += "<option value='0'>portable</option>\n";
  if(config.dynamic_model == 1) webpage += "<option value='1' selected>sea</option>\n"; else webpage += "<option value='1'>sea</option>\n";
  if(config.dynamic_model == 2) webpage += "<option value='2' selected>automotive</option>\n"; else webpage += "<option value='2'>automotive</option>\n";
  webpage += "</select>\n</td><td>dynamic_model: Here you can choose the dynamic model of the Ublox  (0=portable, 1=sea, 2=automotive). As 'sea' has some disadvantages (max speed is limited to 40 knots, only sea-level..), my advice is to stay with 'portable'. </td>\n</tr>\n"; 
    #ifdef TRACKSPEED
  //Coordinates 
  webpage += "<tr>\n<td>Startline lon1</td><td>\n";
  webpage += "<input size='10' type='text' required name='p1_lon' value="+String(config.p1_lon,7)+">\n";
  webpage += "</td><td>Coördinate 1 longitude.Start-line defined bij Start-point (p1) and perpendicular to the Start - Finish line !</td>\n</tr>\n"; 
  webpage += "<tr>\n<td>Startline lat1</td><td>\n";
  webpage += "<input size='10' type='text' required name='p1_lat' value="+String(config.p1_lat,7)+">\n";
  webpage += "</td><td>Coördinate 1 latitude.</td>\n</tr>\n";
  webpage += "<tr>\n<td>Finishline lon2</td><td>\n";
  webpage += "<input size='10' type='text' required name='p2_lon' value="+String(config.p2_lon,7)+">\n";
  webpage += "</td><td>Coördinate 2 longitude. Finish line is defined by Finish-point (p2) and perpendicular to the Start - Finish line !</td>\n</tr>\n"; 
  webpage += "<tr>\n<td>Finishline lat2</td><td>\n";
  webpage += "<input size='10' type='text' required name='p2_lat' value="+String(config.p2_lat,7)+">\n";
  webpage += "</td><td>Coördinate 2 latitude.</td>\n</tr>\n"; 
  #endif
   // 3. Sluit het uitklapbare gedeelte
  webpage += "</tbody>\n";
  #ifdef T5_E_PAPER
  //Screen orientation
  webpage += "<tr><td>screen_orientation</td><td>\n<select id='screen_orientation' name='screen_orientation'>\n";
  Drop_down_menu(config.screen_orientation,0,"Default screen orientation",webpage);
  Drop_down_menu(config.screen_orientation,1,"Upside down screen orientation",webpage);
  webpage += "</select>\n</td><td>screen_orientation: Screen can be turned upside down</td>\n</tr>\n"; 
  #endif    //T5_EPAPER
  //logTXT
  webpage += "<tr><td>logTXT</td><td>\n<select id='logTXT' name='logTXT'>\n";
  if(config.logTXT == 1) webpage += "<option value='1' selected>LOG TXT ON</option>\n"; else webpage += "<option value='1'>LOG TXT ON</option>\n";
  if(config.logTXT == 0) webpage += "<option value='0' selected>LOG TXT OFF</option>\n"; else webpage += "<option value='0'>LOG TXT OFF</option>\n";
  webpage += "</select>\n</td><td>logTXT: Text file with errorlogs and status information. At shutdown, session results are written to this file.</td>\n</tr>\n"; 
  //logSBP
  webpage += "<tr><td>logSBP</td><td>\n<select id='logSBP' name='logSBP'>\n";
  if(config.logSBP == 1) webpage += "<option value='1' selected>LOG SBP ON</option>\n"; else webpage += "<option value='1'>LOG SBP ON</option>\n";
  if(config.logSBP == 0) webpage += "<option value='0' selected>LOG SBP OFF</option>\n"; else webpage += "<option value='0'>LOG SBP OFF</option>\n";
  webpage += "</select>\n</td><td>logSBP: To save the GPS data in sbp format. This is the old Locosys GT31 format.The sbp format is ca 70% smaller then ubx.</td>\n</tr>\n";  
  //logUBX
  webpage += "<tr><td>logUBX</td><td>\n<select id='logUBX' name='logUBX'>\n";
  if(config.logUBX == 1) webpage += "<option value='1' selected>LOG UBX ON</option>\n"; else webpage += "<option value='1'>LOG UBX ON</option>\n";
  if(config.logUBX == 0) webpage += "<option value='0' selected>LOG UBX OFF</option>\n"; else webpage += "<option value='0'>LOG UBX OFF</option>\n";
  webpage += "</select>\n</td><td>logUBX: To save the GPS data in ubx format. Fileformat accepted by gp3s.</td>\n</tr>\n";  
  //logGPY  
  webpage += "<tr><td>logGPY</td><td>\n<select id='logGPY' name='logGPY'>\n";
  if(config.logGPY == 1) webpage += "<option value='1' selected>LOG GPY ON</option>\n"; else webpage += "<option value='1'>LOG GPY ON</option>\n";
  if(config.logGPY == 0) webpage += "<option value='0' selected>LOG GPY OFF</option>\n"; else webpage += "<option value='0'>LOG GPY OFF</option>\n";
  webpage += "</select>\n</td><td>logGPY: To save the GPS data in the new open source format .gpy. Fileformat accepted by gp3s. Highly recommended, smallest filesize ! </td>\n</tr>\n";  
  //logGPX  
  webpage += "<tr><td>logGPX</td><td>\n<select id='logGPX' name='logGPX'>\n";
  if(config.logGPX == 1) webpage += "<option value='1' selected>LOG GPX ON</option>\n"; else webpage += "<option value='1'>LOG GPX ON</option>\n";
  if(config.logGPX == 0) webpage += "<option value='0' selected>LOG GPX OFF</option>\n"; else webpage += "<option value='0'>LOG GPX OFF</option>\n";
  webpage += "</select>\n</td><td>logGPX: To save the GPS data in gpx format @ 1Hz, for video overlay or other purposes.</td>\n</tr>\n";  

  //timezone
  webpage += "<tr>\n<td>timezone</td><td>\n<select id='timezone' name='timezone' type='number'>\n"; 
  Drop_down_menu(config.timezone,-11.0,"-11 (Pacific/Samoa)",webpage);
  Drop_down_menu(config.timezone,-10.0,"-10 (US/Hawaii)",webpage);
  Drop_down_menu(config.timezone,-9.5,"-9:30 (Pacific/Marquesas)",webpage);
  Drop_down_menu(config.timezone,-9.0,"-9 (US/Alaska)",webpage);
  Drop_down_menu(config.timezone,-8.0,"-8 (US/Pacific)",webpage);
  Drop_down_menu(config.timezone,-7.0,"-7 (US/Montaain)",webpage); 
  Drop_down_menu(config.timezone,-6.0,"-6 (US/Central)",webpage);
  Drop_down_menu(config.timezone,-5.0,"-5 (US/Eastern)",webpage); 
  Drop_down_menu(config.timezone,-4.0,"-4 (Canada/Atlantic)",webpage); 
  Drop_down_menu(config.timezone,-3.5,"-3:30 (Canada/Newfoundland)",webpage); 
  Drop_down_menu(config.timezone,-3.0,"-3 (Brazil/East)",webpage); 
  Drop_down_menu(config.timezone,-2.0,"-2 (Brazil/DeNoronha)",webpage);
  Drop_down_menu(config.timezone,-1.0,"-1 (Atlantic/CapVerde)",webpage); 
  Drop_down_menu(config.timezone,0.0,"GMT(Europe/London)",webpage);
  Drop_down_menu(config.timezone,1.0,"CET(Europe/Brussels)",webpage);
  Drop_down_menu(config.timezone,2.0,"CET+1(Europe/Athens)",webpage);
  Drop_down_menu(config.timezone,3.0,"+3 (Turkey)",webpage);  
  Drop_down_menu(config.timezone,3.5,"+3:30 (Iran)",webpage);
  Drop_down_menu(config.timezone,4.0,"+4 (Indian/Mauritius)",webpage);
  Drop_down_menu(config.timezone,5.0,"+5 (Indian/Maldives)",webpage);
  Drop_down_menu(config.timezone,5.5,"+5:30 (Asia/Calcutta)",webpage);
  Drop_down_menu(config.timezone,5.75,"+5:45 (Asia/Katmandu)",webpage);
  Drop_down_menu(config.timezone,6.0,"+6 (Asia/Omsk)",webpage);
  Drop_down_menu(config.timezone,6.5,"+6:30 (Asia/Rangoon)",webpage);
  Drop_down_menu(config.timezone,7.0,"+7 (Asia/Bangkok)",webpage);
  Drop_down_menu(config.timezone,8.0,"+8 (Australia/Perth)",webpage);
  Drop_down_menu(config.timezone,8.75,"+8:45 (Australia/Eucla)",webpage);
  Drop_down_menu(config.timezone,9.0,"+9 (Japan)",webpage); 
  Drop_down_menu(config.timezone,9.5,"+9:30 (Australia/South)",webpage);
  Drop_down_menu(config.timezone,10.0,"+10 (Australia/Sydney)",webpage);
  Drop_down_menu(config.timezone,10.5,"+10:30 (Australia/LHI)",webpage);
  Drop_down_menu(config.timezone,11.0,"+11 (Pacific/Noumea)",webpage);
  Drop_down_menu(config.timezone,12.0,"+12 (NZ)",webpage);
  Drop_down_menu(config.timezone,12.75,"+12:45 (Pacific/Chatham)",webpage);
  Drop_down_menu(config.timezone,13.0,"+13 (Pacific/Fakaofo)",webpage);
  Drop_down_menu(config.timezone,14.0,"+14 (Pacific/Kiritimati)",webpage);    
  webpage += "</select>\n</td><td>timezone: The local time difference in hours with UTC (can be fractional / negative ! )<a href='https://en.wikipedia.org/wiki/List_of_UTC_offsets' target='_blank'>this Link</a></td>\n</tr>\n";
  //timezone daylight saving
  webpage += "<tr><td>timezone_DST</td><td>\n<select id='timezone_DST' name='timezone_DST'>\n";
  if(config.timezone_DST == 1) webpage += "<option value='1' selected>DAYLIGHT SAVING ON</option>\n"; else webpage += "<option value='1'>DAYLIGHT SAVING ON</option>\n";
  if(config.timezone_DST == 0) webpage += "<option value='0' selected>DAYLIGHT SAVING OFF</option>\n"; else webpage += "<option value='0'>DAYLIGHT SAVING OFF</option>\n";
  webpage += "</select>\n</td><td>For automatic switching to summertime / wintertime (daylight saving) </td>\n</tr>\n";  
  //filenaming  
  webpage += "<tr><td>file_date_time</td><td>\n<select id='file_date_time' name='file_date_time'>\n";
  Drop_down_menu(config.file_date_time,0,"name_MAC_index",webpage);
  Drop_down_menu(config.file_date_time,1,"name_date_time",webpage);   
  Drop_down_menu(config.file_date_time,2,"date_time_name",webpage);
  Drop_down_menu(config.file_date_time,3,"name_date_time_MAC",webpage);
  webpage += "</select>\n</td><td>file_date_time: To choose the type of filenaming between filename_MAC_count or filename_date_time or date_time_filename or name_date_time_MAC.</td>\n</tr>\n"; 
  //UBXfile
  webpage += "<tr>\n<td>UBXfile</td><td>\n";
  webpage += "<input size='10' type='text' required name='UBXfile' value="+attr(config.UBXfile)+">\n";
  webpage += "</td><td>UBXfile: Here you can set the desired file name (max 10 char!), this is completed with the (unique) MAC address of the ESP32 and a suffix from 000 to 999 or the timestamp when the logging started.</td>\n</tr>\n";
  //Sleep_info
  webpage += "<tr>\n<td>Sleep_info</td><td>\n";
  webpage += "<input size='21' type='text' required name='Sleep_info' value="+attr(config.Sleep_info)+">\n";//size 20 -> 21
  webpage += "</td><td>Sleep_info:  Text appears in sleep_screen.</td>\n</tr>\n";
  

  //reboot the esp
  webpage += "<tr><td>reboot</td><td>\n<select id='reboot' name='reboot'>\n";
  webpage += "<option value='yes' selected>yes</option>\n";
  webpage += "<option value='no'>no</option>\n";
  webpage += "</select>\n</td><td>reboot: reboot after upload (new config will only load@boot)</td>\n</tr>\n";  
   // 3. De aangepaste JavaScript-functie die ook de knopkleur en tekst bijwerkt
  // GPS nerd settings: toggle in the Name header, state kept in the browser.
  webpage += F("<script>function toggleMenu(){var x=document.getElementById('extra_instellingen'),on=x.style.display=='none';"
               "x.style.display=on?'table-row-group':'none';document.getElementById('toggleBtn').classList.toggle('on',on);"
               "try{localStorage.setItem('nerd',on?'1':'0')}catch(e){}}"
               "try{if(localStorage.getItem('nerd')=='1')toggleMenu()}catch(e){}</script>\n");
}

 const char html_config_footer[] PROGMEM = R"=====(
     </table>
    <button class="button" type="submit">Submit</button>
</FORM>
<script>document.querySelectorAll('.cfg tr').forEach(function(r){var t=r.cells;if(t.length<3||r.querySelector('th'))return;t[0].classList.add('i');t[0].onclick=function(){document.getElementById('info-t').textContent=t[0].textContent.trim();document.getElementById('info-x').innerHTML=t[2].innerHTML;document.getElementById('info').showModal()}})</script>
  )=====";
