#pragma once

#include <Arduino.h>

// Serve with: server.send_P(200, "text/html; charset=utf-8", BOXRFID_WEB_DASHBOARD);
// Settings labels are read from /api/settings. Catalogs are fetched on demand.
static const char BOXRFID_WEB_DASHBOARD[] PROGMEM = R"BOXRFIDHTML(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#07111b"><title>BoxRFID · Filament Control</title>
<style>
.u1-head-grid,.u1-choice-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}.u1-head{background:#091824;border:1px solid #28485a;border-radius:16px;min-height:145px;padding:15px;text-align:left;color:var(--text);cursor:pointer;display:flex;flex-direction:column;gap:6px}.u1-head:hover,.u1-head:focus-visible{border-color:var(--teal);background:#102b34}.u1-head-top{display:flex;justify-content:space-between;align-items:center;font-size:17px;font-weight:800}.u1-nozzle{position:relative;display:block;width:35px;height:35px;background:#233d4b;border:2px solid #ffffff99;border-radius:11px 11px 8px 8px;box-shadow:inset 0 -7px 0 #0003}.u1-nozzle:after{content:"";position:absolute;left:8px;bottom:-7px;width:15px;height:7px;background:inherit;clip-path:polygon(0 0,100% 0,65% 100%,35% 100%)}.u1-material{font-weight:750;font-size:18px}.u1-muted{color:var(--muted);font-size:13px}.u1-search-id{display:flex;align-items:end;gap:10px;margin-bottom:14px}.u1-search-id label{display:grid;gap:6px;flex:1}.u1-search-id input{width:100%;min-width:0;background:#091620;color:var(--text);padding:11px;border:1px solid var(--stroke);border-radius:10px}.u1-breadcrumb{color:var(--teal2);margin:14px 0 9px}.u1-choice{padding:12px;text-align:left;min-width:0;background:#0b1c29;border:1px solid var(--stroke);border-radius:12px;color:var(--text);cursor:pointer}.u1-choice:hover{border-color:var(--teal)}.u1-color{display:inline-block;width:20px;height:20px;border-radius:6px;border:1px solid #ffffff80;vertical-align:middle;margin-right:8px}.u1-selected{margin:16px 0;padding:16px;background:#102e30;border:1px solid #28605e;border-radius:14px}.u1-selected h3{margin:0 0 8px}.u1-selected button{margin-top:12px}.u1-selected p{margin:6px 0}.u1-choice-grid:empty,.u1-breadcrumb:empty{display:none}@media(max-width:560px){.u1-head-grid{gap:8px}.u1-head{min-height:128px;padding:11px}.u1-choice-grid{grid-template-columns:1fr}}

:root{color-scheme:dark;--bg:#07111b;--surface:#0d1b28;--surface2:#122433;--stroke:#20394b;--text:#eef6fa;--muted:#99adbb;--teal:#20d6ca;--teal2:#83fff0;--good:#57ddb0;--warn:#ffd27b;--bad:#ff8f91;--radius:18px;font:15px/1.5 Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif}*{box-sizing:border-box}body{margin:0;min-height:100vh;background:radial-gradient(ellipse at 75% -18%,#16404f 0,transparent 46%),var(--bg);color:var(--text)}button,input{font:inherit}button,a{touch-action:manipulation}button:focus-visible,a:focus-visible,input:focus-visible{outline:3px solid var(--teal2);outline-offset:3px}.shell{min-height:100vh;display:grid;grid-template-columns:224px minmax(0,1fr)}aside{border-right:1px solid var(--stroke);background:#091520d9;padding:24px 14px;display:flex;flex-direction:column;gap:26px}.brand{display:flex;align-items:center;gap:11px;padding:0 10px}.brand-mark{width:37px;height:37px;border-radius:12px;background:linear-gradient(145deg,var(--teal),#15998f);display:grid;place-items:center;color:#06201e;font-weight:900;font-size:19px;box-shadow:0 5px 22px #20d6ca26}.brand strong{display:block;letter-spacing:.04em;font-size:17px}.brand small{display:block;color:var(--muted);font-size:11px}.nav{display:grid;gap:6px}.nav button{width:100%;display:flex;align-items:center;gap:12px;text-align:left;background:transparent;color:var(--muted);border:1px solid transparent;border-radius:12px;padding:11px 12px;cursor:pointer;min-height:44px}.nav button:hover{background:#ffffff08;color:var(--text)}.nav button[aria-current=page]{background:#123a3c;border-color:#1a615d;color:var(--teal2)}.nav .ico{width:20px;text-align:center;font-size:17px}.side-foot{margin-top:auto;padding:12px 10px;color:var(--muted);font-size:12px}.side-foot a{color:var(--teal2)}main{min-width:0;max-width:1220px;width:100%;padding:0 36px 48px;margin:0 auto}.topbar{height:74px;border-bottom:1px solid #20394b99;display:flex;align-items:center;justify-content:space-between;gap:16px}.crumb{font-size:13px;color:var(--muted)}.crumb strong{color:var(--text);font-weight:600}.health{display:flex;align-items:center;gap:9px;color:var(--muted);font-size:12px}.led{width:8px;height:8px;border-radius:50%;background:#687985;box-shadow:0 0 0 4px #ffffff08}.led.online{background:var(--good);box-shadow:0 0 0 4px #57ddb01c}.led.offline{background:var(--warn)}.content{padding-top:30px}.view{display:none}.view.active{display:block}.page-head{display:flex;justify-content:space-between;align-items:flex-end;gap:20px;margin:0 0 24px}.eyebrow{color:var(--teal);font-size:11px;font-weight:750;letter-spacing:.14em;text-transform:uppercase;margin:0 0 6px}h1{font-size:clamp(25px,3vw,34px);line-height:1.12;letter-spacing:-.035em;margin:0}h2{font-size:16px;letter-spacing:-.01em;margin:0}.lede{color:var(--muted);margin:9px 0 0;max-width:650px}.grid{display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:16px}.card{grid-column:span 6;min-width:0;background:linear-gradient(150deg,#102130,#0c1925);border:1px solid var(--stroke);border-radius:var(--radius);padding:20px;box-shadow:0 14px 40px #00000014}.card.wide{grid-column:span 12}.card.third{grid-column:span 4}.card-head{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:12px}.card p{color:var(--muted);margin:5px 0 16px}.glyph{display:grid;place-items:center;width:38px;height:38px;border-radius:12px;background:#20d6ca15;color:var(--teal);font-size:18px}.primary,.secondary,.quiet{min-height:46px;border-radius:12px;padding:10px 16px;border:1px solid transparent;font-weight:700;cursor:pointer}.primary{background:var(--teal);color:#05201f;box-shadow:0 6px 20px #20d6ca1a}.primary:hover{background:var(--teal2)}.secondary{background:#152a39;border-color:#2a485b;color:var(--text)}.secondary:hover,.quiet:hover{border-color:#397083;background:#1a3040}.quiet{background:transparent;border-color:var(--stroke);color:var(--muted)}button:disabled{opacity:.48;cursor:not-allowed;box-shadow:none}.actions{display:flex;gap:10px;flex-wrap:wrap}.stat-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}.stat{padding:12px;border:1px solid #20394b;border-radius:12px;background:#091620}.stat span{display:block;color:var(--muted);font-size:11px;text-transform:uppercase;letter-spacing:.08em}.stat strong{display:block;margin-top:3px;font-size:15px;overflow-wrap:anywhere}.badge{display:inline-flex;align-items:center;gap:7px;border-radius:99px;background:#ffffff0b;padding:5px 10px;font-size:12px;color:var(--muted)}.badge::before{content:"";width:7px;height:7px;background:#637784;border-radius:50%}.badge.good{color:#aaf1d5;background:#57ddb012}.badge.good::before{background:var(--good)}.badge.warn{color:#ffe0a2;background:#ffd27b12}.badge.warn::before{background:var(--warn)}.scan-box{border:1px solid #28605e;background:linear-gradient(130deg,#103332,#0d2028);border-radius:16px;padding:18px}.scan-result{display:none;margin-top:16px}.scan-result.show{display:block}.result-title{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:14px}.result-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}.field{min-width:0;padding:12px;background:#08151f;border:1px solid #20394b;border-radius:12px}.field span{display:block;color:var(--muted);font-size:11px;text-transform:uppercase;letter-spacing:.07em;margin-bottom:3px}.field strong{display:block;overflow-wrap:anywhere;font-size:14px}.color-value{display:flex;align-items:center;gap:8px}.swatch{display:inline-block;flex:0 0 30px;width:30px;height:30px;border-radius:7px;border:1px solid #ffffff70;background:#555}.color-caption{display:flex;flex-direction:column;line-height:1.25}.color-caption small{color:var(--muted);font-weight:500}.settings-tabs{display:flex;gap:8px;overflow-x:auto;border-bottom:1px solid var(--stroke);margin:-4px 0 18px;padding-bottom:10px}.settings-tab{flex:0 0 auto;min-height:40px;padding:8px 16px;border:1px solid var(--stroke);border-radius:11px;background:#0a1722;color:var(--muted);font-weight:700;cursor:pointer}.settings-tab.active{color:var(--teal2);background:#123a3c;border-color:#1a615d}.settings-pane{display:none}.settings-pane.active{display:block}.range-wrap{display:grid;grid-template-columns:52px minmax(110px,270px);align-items:center;gap:12px}.range-wrap output{text-align:right;font-variant-numeric:tabular-nums;color:var(--teal2);font-weight:750}.range-wrap input[type=range]{width:100%;accent-color:var(--teal);cursor:pointer}.os-fields-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px 12px;margin-top:10px}.os-field-row{display:flex;align-items:center;justify-content:space-between;gap:12px;min-width:0;min-height:44px;margin:0;padding:8px 12px;border:1px solid var(--stroke);border-radius:11px;background:#091620;color:var(--text)}.os-field-row strong{min-width:0;overflow-wrap:anywhere}.os-field-row input{flex:0 0 auto;margin:0}@media(max-width:640px){.os-fields-grid{grid-template-columns:1fr}}.notice{border:1px solid #55462d;background:#30281955;color:#f5d69c;border-radius:12px;padding:12px 14px;font-size:13px}.planned{position:relative;overflow:hidden}.planned::after{content:"IN PLANUNG";position:absolute;right:13px;top:13px;color:#b9c9d2;background:#ffffff0c;padding:4px 8px;border-radius:99px;font-size:9px;font-weight:800;letter-spacing:.08em}.planned button{margin-top:5px}.form-row{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:14px 0;border-bottom:1px solid #20394b}.form-row:last-child{border-bottom:0}.form-row small{display:block;color:var(--muted)}.inline-link{color:var(--teal2);text-decoration:none;font-weight:700}.inline-link:hover{text-decoration:underline}.file{max-width:100%;color:var(--muted)}.progress{height:6px;background:#1b3040;border-radius:99px;overflow:hidden;margin-top:13px;display:none}.progress.show{display:block}.progress i{display:block;width:0;height:100%;background:var(--teal);transition:width .12s}.feedback{min-height:24px;color:var(--muted);font-size:13px;margin:10px 0 0}.feedback.error{color:var(--bad)}.feedback.ok{color:var(--good)}.empty{color:var(--muted);padding:18px;border:1px dashed #294557;border-radius:13px}.mobile-nav{display:none}
@media(max-width:850px){.shell{grid-template-columns:1fr}aside{display:none}main{padding:0 20px 96px}.topbar{height:62px}.content{padding-top:24px}.mobile-nav{display:flex;position:fixed;z-index:5;bottom:0;left:0;right:0;justify-content:space-around;gap:3px;padding:8px max(8px,env(safe-area-inset-left)) calc(8px + env(safe-area-inset-bottom));background:#08141fee;border-top:1px solid var(--stroke);backdrop-filter:blur(16px)}.mobile-nav button{flex:1;min-width:0;border:0;background:transparent;color:var(--muted);border-radius:10px;padding:7px 3px;min-height:48px;font-size:10px}.mobile-nav button[aria-current=page]{color:var(--teal2);background:#123a3c}.mobile-nav .ico{display:block;font-size:17px;line-height:1.2}.page-head{align-items:flex-start;flex-direction:column}.card.third{grid-column:span 6}}
@media(max-width:560px){main{padding-left:15px;padding-right:15px}.content{padding-top:20px}.grid{gap:11px}.card,.card.third{grid-column:span 12;padding:16px;border-radius:15px}.stat-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.result-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.page-head{margin-bottom:18px}.page-head .primary{width:100%}.scan-box{padding:14px}.actions>*{flex:1}.result-title{align-items:flex-start;flex-direction:column}}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{scroll-behavior:auto!important;transition:none!important}}

.settings-tabs{flex-wrap:wrap;overflow:visible}
#view-settings [hidden]{display:none}
#view-settings :is(select,input:not([type=checkbox],[type=range],[type=file])){
  min-width:0;max-width:100%;font:inherit;font-size:1rem;background:#08151f;color:var(--text);border:1px solid #2a485b;border-radius:10px;padding:10px 12px;min-height:44px
}
#view-settings select:focus-visible{outline:3px solid var(--teal2);outline-offset:3px}
#view-settings input[type=checkbox]{width:20px;height:20px;accent-color:var(--teal);flex-shrink:0}
#view-settings .feedback{margin:8px 0 0;min-height:0}
#view-settings .feedback:empty{margin:0}
#view-settings .feedback.ok{color:var(--good)}
#view-settings .feedback.error{color:var(--bad)}
#view-settings fieldset{margin:0;padding:0;border:0;min-width:0}
.catalog-kinds{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:7px;margin:12px 0 16px;padding:5px;border:1px solid var(--stroke);border-radius:14px;background:#07131d}
.catalog-kind-source{position:absolute!important;width:1px!important;height:1px!important;opacity:0!important;pointer-events:none!important}
.catalog-kind{min-width:0;min-height:42px;padding:8px 10px;border:1px solid transparent;border-radius:10px;background:transparent;color:var(--muted);font:inherit;font-weight:650;cursor:pointer}
.catalog-kind:hover{background:#ffffff08;color:var(--text)}
.catalog-kind.active{border-color:#1a615d;background:#123a3c;color:var(--teal2)}
.catalog-tools{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:10px;align-items:center;margin-bottom:12px}
.catalog-search{display:flex;align-items:center;gap:8px;min-width:0;min-height:46px;padding:0 12px;border:1px solid var(--stroke);border-radius:12px;background:#08151f;color:var(--muted)}
.catalog-search-icon{font-size:23px;line-height:1}
.catalog-search input{width:100%;min-width:0;margin:0;padding:8px 0;border:0;background:transparent;outline:0}
.catalog-tools button{min-height:46px;white-space:nowrap}
.catalog-row,.catalog-actions,.catalog-edit,.storage-head{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
.storage-head{justify-content:space-between;margin:10px 0}
#qidiCatalogInfo,#sdPath{flex:1 1 190px;overflow-wrap:anywhere;margin:0}
.cfg-row{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:10px 14px;align-items:center;padding:18px 0}
.cfg-row>:first-child{grid-column:1/-1}
.cfg-row label,.catalog-edit label{font-weight:650}
.cfg-row input{width:100%;min-width:0;min-height:44px}
.cfg-row input[type=file],.cfg-row small{color:var(--muted)}
.cfg-row ::file-selector-button{border:1px solid #2a485b;border-radius:10px;color:var(--text);background:#152a39;padding:12px;margin-right:10px;cursor:pointer}
#printerForm{border-top:1px solid var(--stroke)}
#qidiSavedBadge{margin-left:8px}
#sdStats{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:10px}
#sdUsage{margin:12px 0;width:100%;accent-color:var(--teal)}
#sdEntries{border-block:1px solid var(--stroke);padding:4px 0}
#sdEntries>*{display:flex;gap:12px;align-items:center;justify-content:space-between;padding:10px;width:100%;overflow-wrap:anywhere}
#sdEntries small{white-space:nowrap;color:var(--muted)}
#sdEntries button{border:0;background:#ffffff05;color:var(--teal2);text-align:left;cursor:pointer}
#sdFormat{color:var(--bad);border-color:#66333b;margin-top:18px}
@media(max-width:660px){.cfg-row{grid-template-columns:minmax(0,1fr)}.cfg-row button{width:100%}.catalog-kinds{gap:3px;padding:3px}.catalog-kind{padding:7px 3px;font-size:13px}.catalog-tools{grid-template-columns:minmax(0,1fr)}.catalog-tools button{width:100%}}
#catalogPanel{margin-top:16px}
#catalogPanel .card-head{flex-wrap:wrap}
.catalog-tools>*{flex:1 1 155px}
.catalog-tools button{flex:0 1 auto}
#catalogList{list-style:none;padding:0;margin:14px 0;max-height:24rem;overflow:auto;overscroll-behavior:contain;border:1px solid var(--stroke);border-radius:12px;background:#091620}
#catalogList:empty{display:none}
.catalog-row{padding:9px 12px}
.catalog-row+.catalog-row{border-top:1px solid var(--stroke)}
.catalog-row:hover{background:#102130}
.catalog-row strong{display:block;min-width:0;flex:1 1 110px;overflow-wrap:anywhere}
.catalog-row small{display:block;font-weight:450;color:var(--muted);font-variant-numeric:tabular-nums}
.catalog-actions{margin-left:auto;gap:6px}
.catalog-actions button{min-height:40px;padding:7px 12px;font-size:14px}
.catalog-actions .quiet,#catalogReset{color:var(--bad)}
#catalogEditor{background:var(--surface);color:var(--text);border:1px solid #2a485b;border-radius:18px;padding:20px;width:min(440px,92vw);box-shadow:0 18px 70px #0007}
#catalogEditor::backdrop{background:#030b13c9}
.catalog-edit{margin:16px 0;align-items:end}
.catalog-edit label{flex:1 1 180px;min-width:0}
.catalog-edit label.id-field{flex:0 1 96px}
.catalog-edit input{display:block;margin-top:5px;width:100%}
#view-settings #catalogColor{padding:4px;width:54px;height:46px;cursor:pointer}
#catalogEditor .actions{justify-content:flex-end;margin-top:16px}
@media(max-width:560px){
  .settings-tabs{display:grid;grid-template-columns:repeat(2,minmax(0,1fr))}
  .settings-tab{min-height:44px;padding:8px 4px}
  #view-settings .form-row{flex-wrap:wrap;gap:8px}
  #view-settings .form-row>span{flex:1 1 140px}
  #view-settings .range-wrap{width:100%}
  .catalog-tools button,.catalog-actions{flex:1 1 100%}
  .catalog-actions button{flex:1;min-height:44px}
  .mobile-nav button{overflow-wrap:anywhere}
}
</style></head><body><div class="shell">
<aside><div class="brand"><div class="brand-mark" aria-hidden="true">B</div><div><strong>BoxRFID</strong><small>Filament Control</small></div></div><nav class="nav" aria-label="Hauptnavigation">
<button data-view="overview" aria-current="page"><span class="ico">⌂</span>Übersicht</button><button data-view="read"><span class="ico">⌕</span>Tag lesen</button><button data-view="write"><span class="ico">✎</span>Tag schreiben</button><button data-view="u1"><span class="ico">▣</span>U1 Toolheads</button><button data-view="spoolman"><span class="ico">◉</span>Spoolman</button><button data-view="system"><span class="ico">⚙</span>System</button><button data-view="settings"><span class="ico">☷</span>Einstellungen</button></nav><div class="side-foot">CYD · 320 × 240<br><a href="/wifi">WLAN einrichten</a></div></aside>
<main><header class="topbar"><div class="crumb">BoxRFID <span aria-hidden="true">/</span> <strong id="crumb">Übersicht</strong></div><div class="health"><span class="led" id="wifiLed"></span><span id="wifiText">WLAN wird geprüft</span><span class="led" id="nfcLed"></span><span id="nfcText">PN532</span></div></header><div class="content">
<section class="view active" id="view-overview"><div class="page-head"><div><p class="eyebrow">FILAMENT CONTROL</p><h1>Alles im Blick.</h1><p class="lede">Tags lesen, beschreiben und an den Snapmaker U1 senden.</p></div><span class="badge" id="overviewBadge">Gerätestatus wird geladen</span></div><div class="grid">
<article class="card"><div class="card-head"><div><p class="eyebrow">NFC</p><h2>Tag lesen</h2></div><span class="glyph" aria-hidden="true">⌕</span></div><p>QIDI und OpenSpool automatisch erkennen und Daten prüfen.</p><button class="primary" data-go="read">Scan öffnen</button></article>
<article class="card planned"><div class="card-head"><div><p class="eyebrow">NFC</p><h2>Tag schreiben</h2></div><span class="glyph" aria-hidden="true">✎</span></div><p>QIDI, OpenSpool Standard und Extended.</p><button class="secondary" disabled aria-disabled="true">Schreibablauf folgt</button></article>
<article class="card"><div class="card-head"><div><p class="eyebrow">SNAPMAKER</p><h2>U1 Toolheads</h2></div><span class="glyph" aria-hidden="true">▣</span></div><p>Filamentdaten einem Toolhead zuweisen.</p><button class="secondary" data-go="u1" data-key="U1Toolheads"></button></article>
<article class="card"><div class="card-head"><div><p class="eyebrow">INVENTAR</p><h2>Spoolman</h2></div><span class="glyph" aria-hidden="true">◉</span></div><p>Spulen suchen und Tagdaten daraus übernehmen.</p><button class="secondary" data-go="spoolman" data-key="Spoolman"></button></article>
<article class="card wide"><div class="card-head"><h2>Gerätestatus</h2><button class="quiet" id="refreshStatus">Aktualisieren</button></div><div class="stat-grid"><div class="stat"><span>WLAN</span><strong id="statusWifi">–</strong></div><div class="stat"><span>IP-Adresse</span><strong id="statusIp">–</strong></div><div class="stat"><span>NFC-Leser</span><strong id="statusNfc">–</strong></div></div></article></div></section>

<section class="view" id="view-read"><div class="page-head"><div><p class="eyebrow">TAG VERWALTUNG</p><h1>Tag lesen</h1><p class="lede">Lege einen Tag an den PN532. Format und Filamentdaten werden erkannt, soweit das Tagformat unterstützt wird.</p></div></div><article class="card wide"><div class="scan-box"><div class="card-head"><div><p class="eyebrow">BEREIT ZUM SCANNEN</p><h2>Tag an den Leser halten</h2></div><span class="glyph" aria-hidden="true">⌕</span></div><p>Der Scan wartet bis zu fünf Sekunden auf einen Tag.</p><button class="primary" id="scanButton">Scan starten</button><p class="feedback" id="scanFeedback" role="status" aria-live="polite"></p></div><div class="scan-result" id="scanResult" aria-live="polite"><div class="result-title"><h2>Erkannte Tagdaten</h2><span class="badge good" id="tagFormat">Erkannt</span></div><div class="result-grid"><div class="field"><span>UID</span><strong id="tagUid">–</strong></div><div class="field"><span>Format</span><strong id="tagType">–</strong></div><div class="field"><span>Hersteller</span><strong id="tagBrand">–</strong></div><div class="field"><span>Material</span><strong id="tagMaterial">–</strong></div><div class="field"><span>Variante</span><strong id="tagSubtype">–</strong></div><div class="field"><span>Farbe</span><strong class="color-value"><i class="swatch" id="tagSwatch"></i><span class="color-caption"><span id="tagColor">–</span><small id="tagColorHex">–</small></span></strong></div></div></div></article></section>

<section class="view" id="view-write"><div class="page-head"><div><p class="eyebrow">TAG ERSTELLEN</p><h1>Tag schreiben</h1><p class="lede">Schreibprofile für QIDI und OpenSpool Standard/Extended werden aufgebaut.</p></div></div><article class="card wide"><div class="notice">Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.</div><div class="form-row"><div><strong>Zielformat</strong><small>QIDI · OpenSpool Standard · OpenSpool Extended</small></div><button class="secondary" disabled>In Planung</button></div><div class="form-row"><div><strong>Datenquelle</strong><small>Manuelle Auswahl · gelesener Tag · Spoolman</small></div><button class="secondary" disabled>In Planung</button></div></article></section>

<section class="view" id="view-u1">
<div class="page-head"><div><p class="eyebrow">SNAPMAKER U1</p><h1 data-key="U1Toolheads"></h1></div><button class="quiet" id="u1Refresh" data-key="IntegrationRefresh"></button></div>
<details class="card wide" style="margin-bottom:16px"><summary data-key="IntegrationConnection"></summary><label class="form-row"><span data-key="IntegrationU1Host"></span><input id="u1Host" maxlength="63" autocomplete="off"></label><label class="form-row"><span data-key="IntegrationU1Port"></span><input id="u1Port" type="number" min="1" max="65535" value="7125"></label><div class="actions"><button class="primary" id="saveU1" data-key="CatalogSave"></button></div><p id="u1ConfigFeedback" class="feedback" role="status"></p></details>
<article class="card wide" id="u1Overview"><div class="card-head"><h2 data-key="U1Toolheads"></h2><span class="badge" id="u1PrintState"></span></div><div class="u1-head-grid" id="u1Heads"></div><p id="u1StateFeedback" class="feedback" role="status" aria-live="polite"></p></article>
<article class="card wide" id="u1Picker" hidden><div class="card-head"><div><p class="eyebrow" id="u1ChosenHead"></p><h2 data-key="IntegrationChooseSpool"></h2></div><button class="quiet" id="u1Cancel" data-key="Cancel"></button></div>
<div class="u1-search-id"><label><span data-key="IntegrationSpoolId"></span><input id="u1SpoolId" type="number" min="1" max="2147483647" inputmode="numeric"></label><button class="secondary" id="u1Lookup" data-key="IntegrationSearchId"></button></div>
<div class="actions"><button class="secondary" id="u1Browse" data-key="IntegrationSearchManufacturer"></button></div><div class="u1-breadcrumb" id="u1Breadcrumb"></div><div class="u1-choice-grid" id="u1Choices"></div><div class="actions" id="u1Pages" hidden><button class="quiet" id="u1Prev" data-key="IntegrationPrevious"></button><button class="quiet" id="u1Next" data-key="IntegrationNext"></button></div>
<div class="u1-selected" id="u1Selected" hidden><h3 data-key="IntegrationSpoolDetails"></h3><div id="u1SelectedBody"></div><button class="primary" id="u1Assign" data-key="IntegrationAssign"></button></div>
<div class="actions"><button class="secondary" id="u1Send" data-key="IntegrationSendTag"></button></div><p id="u1JobFeedback" class="feedback" role="status" aria-live="polite"></p></article></section>
<section class="view" id="view-spoolman"><div class="page-head"><h1 data-key="Spoolman"></h1></div><div class="grid"><article class="card wide"><h2 data-key="IntegrationConnection"></h2><label class="form-row"><span data-key="IntegrationSpoolmanUrl"></span><input id="smUrl" type="url" maxlength="127" autocomplete="off"></label><div class="actions"><button class="primary" id="saveSm" data-key="CatalogSave"></button><button class="secondary" id="smHealth" data-key="IntegrationTest"></button></div><p id="smConfigFeedback" class="feedback"></p></article><article class="card wide"><h2 data-key="IntegrationSpools"></h2><label class="form-row"><span data-key="IntegrationChooseSpool"></span><select id="smSpool"><option value="" data-key="IntegrationChooseSpool"></option></select></label><div class="actions"><button class="secondary" id="smPrevious" data-key="IntegrationPrevious"></button><button class="primary" id="smLoad" data-key="IntegrationLoadSpools"></button><button class="secondary" id="smNext" data-key="IntegrationNext"></button></div><label class="form-row"><span data-key="TargetFormat"></span><select id="smFormat"><option value="qidi" data-key="QidiTag"></option><option value="basic" data-key="OpenSpoolBasic"></option><option value="standard" data-key="OpenSpoolStandard"></option><option value="extended" data-key="OpenSpoolExtended"></option></select></label><div class="actions"><button class="primary" id="smUse" data-key="IntegrationUseSpool"></button></div><p id="smJobFeedback" class="feedback"></p></article></div></section>

<section class="view" id="view-settings"><div class="page-head"><div><p class="eyebrow" id="settingsEyebrow">GERÄT</p><h1 id="settingsHeading">Einstellungen</h1><p class="lede" id="settingsIntro">Sprache und Verhalten von BoxRFID festlegen.</p></div></div><article class="card wide"><div class="settings-tabs" role="tablist" aria-label="Einstellungskategorien"><button class="settings-tab active" role="tab" aria-selected="true" data-settings-tab="general">Allgemein</button><button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="display">Display</button><button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="openspool" data-key="CatalogOpenSpool"></button>
<button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="qidi" data-key="Qidi"></button>
<button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="sd" data-key="SdCard"></button></div><div class="settings-pane active" data-settings-pane="general"><h2 id="generalHeading">Allgemein</h2><div class="form-row"><div><strong id="languageLabel">Sprache</strong><small id="languageHelp">Gilt für Touchdisplay und Webinterface.</small></div><select id="languageSelect" class="file" style="width:auto;min-width:170px"><option value="1">English</option><option value="0">Deutsch</option><option value="2">Français</option></select></div><label class="form-row"><span><strong id="autoReadLabel">Tag automatisch lesen</strong><small id="autoReadHelp">Tags am Startbildschirm automatisch erkennen.</small></span><input id="settingAutoRead" type="checkbox"></label><label class="form-row"><span><strong id="detailsLabel">Tag-Details anzeigen</strong><small id="detailsHelp">Zusätzliche Informationen nach dem Lesen anbieten.</small></span><input id="settingDetails" type="checkbox"></label><label class="form-row"><span><strong id="rawLabel">Rohdaten anzeigen</strong><small id="rawHelp">JSON-Inhalt des Tags in den Details anzeigen.</small></span><input id="settingRaw" type="checkbox" disabled></label></div><div class="settings-pane" data-settings-pane="display"><h2 id="displaySettingsHeading">Display</h2><label class="form-row setting-range"><span><strong>Helligkeit</strong></span><div class="range-wrap"><output id="brightnessValue">100%</output><input id="settingBrightness" type="range" min="10" max="100" step="1" value="100"></div></label><label class="form-row setting-range"><span><strong>Kontrast</strong></span><div class="range-wrap"><output id="contrastValue">50%</output><input id="settingContrast" type="range" min="10" max="100" step="1" value="50"></div></label><label class="form-row"><span><strong id="dimEnabledLabel">Dimmen aktivieren</strong></span><input id="settingDimEnabled" type="checkbox"></label><label class="form-row"><span><strong>Inaktivität</strong></span><select id="settingDimTimeout" class="file"><option value="0">10 s</option><option value="1">20 s</option><option value="2">30 s</option><option value="3">1 min</option><option value="4">2 min</option><option value="5">5 min</option><option value="6">10 min</option><option value="7">Nie</option></select></label><label class="form-row"><span><strong>Gedimmte Helligkeit</strong></span><select id="settingDimPercent" class="file"><option>5</option><option>10</option><option>15</option><option>20</option><option>25</option><option>30</option><option>40</option><option>50</option><option>60</option><option>70</option><option>80</option><option>90</option></select></label><label class="form-row"><span><strong id="hideTagEnabledLabel">Tag Info ausblenden</strong></span><input id="settingHideTagEnabled" type="checkbox"></label><label class="form-row"><span><strong id="hideTagSecondsLabel">Ausblenden nach</strong></span><select id="settingHideTagSeconds" class="file"><option value="0">Nie</option><option value="2">2 s</option><option value="3">3 s</option><option value="4">4 s</option><option value="5">5 s</option><option value="6">6 s</option><option value="7">7 s</option><option value="8">8 s</option><option value="9">9 s</option><option value="10">10 s</option><option value="11">11 s</option><option value="12">12 s</option><option value="13">13 s</option><option value="14">14 s</option><option value="15">15 s</option><option value="16">16 s</option><option value="17">17 s</option><option value="18">18 s</option><option value="19">19 s</option><option value="20">20 s</option><option value="21">21 s</option><option value="22">22 s</option><option value="23">23 s</option><option value="24">24 s</option><option value="25">25 s</option><option value="26">26 s</option><option value="27">27 s</option><option value="28">28 s</option><option value="29">29 s</option><option value="30">30 s</option></select></label><div class="actions" style="margin-top:16px"><button class="secondary" id="resetDisplay" type="button">Display zurücksetzen</button></div></div><div class="settings-pane" data-settings-pane="openspool"><h2>OpenSpool-Felder</h2><label class="form-row"><span><strong>OpenSpool Durchmesser</strong></span><select id="settingDiameter" class="file"><option value="1.75">1,75 mm</option><option value="2.85">2,85 mm</option></select></label><div class="os-fields-grid"><label class="os-field-row"><strong>Düse</strong><input type="checkbox" class="osField" value="1"></label><label class="os-field-row"><strong>Druckbett</strong><input type="checkbox" class="osField" value="2"></label><label class="os-field-row"><strong>Alpha</strong><input type="checkbox" class="osField" value="4"></label><label class="os-field-row"><strong>Gewicht</strong><input type="checkbox" class="osField" value="8"></label><label class="os-field-row"><strong>Durchmesser</strong><input type="checkbox" class="osField" value="16"></label><label class="os-field-row"><strong>Weitere Farben</strong><input type="checkbox" class="osField" value="32"></label></div></div>
<div class="settings-pane" data-settings-pane="qidi">
  <h2 data-key="CatalogImport"></h2>
  <div class="storage-head">
    <p id="qidiCatalogInfo" role="status"></p>
    <button type="button" class="quiet" id="resetQidiCatalog" data-key="QidiReset" hidden></button>
  </div>
  <fieldset id="catalogSources">
    <form id="fileForm" class="cfg-row">
      <label for="cfgFile" data-key="CatalogFile"></label>
      <input type="file" id="cfgFile" name="cfg" accept=".cfg" required>
      <button type="submit" class="primary" data-key="CatalogUpload" disabled></button>
    </form>
    <div id="printerForm" class="cfg-row">
      <div><label for="printerHost" data-key="CatalogPrinter"></label>
        <span class="badge good" id="qidiSavedBadge" hidden data-key="QidiPrinterSaved"></span></div>
      <input type="text" id="printerHost" inputmode="url" autocomplete="off" autocapitalize="none" spellcheck="false" maxlength="128" placeholder="plus4.fritz.box">
      <button type="button" class="secondary" id="qidiTestButton" data-key="ConnectionTest" disabled></button>
      <small data-key="QidiAddress"></small>
      <button type="button" class="primary" id="qidiDownloadButton" data-key="CatalogDownload" hidden disabled></button>
    </div>
  </fieldset>
  <p id="cfgStatus" class="feedback" role="status"></p>
</div>
<div class="settings-pane" data-settings-pane="sd">
  <div class="storage-head"><h2 data-key="SdCard"></h2>
    <button type="button" class="secondary" id="sdRefresh" data-key="CatalogRefresh"></button>
  </div>
  <p id="sdStatus" class="feedback" role="status"></p>
  <div id="sdSummary" hidden>
    <div id="sdStats"></div>
    <progress id="sdUsage" max="100" value="0"></progress>
    <div id="sdDirectory">
      <div class="storage-head"><strong id="sdPath"></strong><button class="quiet" id="sdUp" data-key="SdUp"></button></div>
      <div id="sdEntries"></div>
      <div class="storage-head"><button class="quiet" id="sdPrev" data-key="Previous"></button>
        <button class="quiet" id="sdNext" data-key="Next"></button></div>
    </div>
    <button type="button" class="quiet" id="sdFormat" data-key="SdFormat" disabled></button>
  </div>
</div>
<div class="actions" style="margin-top:16px"><button class="primary" id="saveSettings" type="button">Einstellungen speichern</button></div><p class="feedback" id="settingsFeedback" role="status" aria-live="polite"></p></article>
<article id="catalogPanel" class="card wide" hidden>
  <fieldset id="catalogControls">
    <div class="card-head">
      <div>
        <p class="eyebrow" id="catalogFormat"></p>
        <h2><span data-key="CatalogDefaults"></span> <small id="catalogCount"></small></h2>
      </div>
      <button class="quiet" id="catalogRefresh" data-key="CatalogRefresh"></button>
    </div>
    <select id="catalogKind" aria-hidden="true" tabindex="-1" class="catalog-kind-source">
      <option value="manufacturers" data-key="Manufacturer"></option>
      <option value="materials" data-key="Material" selected></option>
      <option value="variants" data-key="Variant"></option>
      <option value="colors" data-key="Color"></option>
    </select>
    <div class="catalog-kinds" role="tablist" aria-label="OpenSpool-Kategorien">
      <button type="button" class="catalog-kind" role="tab" data-kind="manufacturers" data-key="Manufacturer"></button>
      <button type="button" class="catalog-kind active" role="tab" aria-selected="true" data-kind="materials" data-key="Material"></button>
      <button type="button" class="catalog-kind" role="tab" data-kind="variants" data-key="Variant"></button>
      <button type="button" class="catalog-kind" role="tab" data-kind="colors" data-key="Color"></button>
    </div>
    <div class="catalog-tools">
      <label class="catalog-search"><span class="catalog-search-icon" aria-hidden="true">⌕</span><input type="search" id="catalogSearch" data-hint="CatalogSearch"></label>
      <button id="catalogAdd" class="primary" data-key="CatalogAdd"></button>
    </div>
    <p id="catalogStatus" class="feedback" role="status"></p>
    <ul id="catalogList"></ul>
    <p id="catalogEmpty" class="empty" data-key="CatalogEmpty" hidden></p>
    <button id="catalogReset" class="quiet" data-key="CatalogReset"></button>
  </fieldset>
  <dialog id="catalogEditor" aria-labelledby="editorHeading">
    <form id="catalogForm">
      <p class="eyebrow" id="editorContext"></p>
      <h2 id="editorHeading"></h2>
      <fieldset id="editorFields">
        <div class="catalog-edit">
          <label><span data-key="CatalogName"></span><input id="catalogName" type="text" required maxlength="47" pattern=".*\S.*" autofocus></label>
          <label class="id-field"><span id="idLabel"></span><input id="catalogId" type="number" min="0" max="255" step="1" required></label>
        </div>
        <div class="catalog-edit" id="colorFields">
          <input id="catalogColor" type="color" aria-labelledby="hexLabel">
          <label><span id="hexLabel" data-key="CatalogHex"></span><input id="catalogHex" type="text" required pattern="#?[a-fA-F0-9]{6}" maxlength="7" placeholder="#RRGGBB" spellcheck="false"></label>
        </div>
        <p id="editorStatus" class="feedback" role="status"></p>
        <div class="actions">
          <button type="button" class="secondary" id="editorCancel" data-key="Cancel"></button>
          <button type="submit" class="primary" data-key="CatalogSave"></button>
        </div>
      </fieldset>
    </form>
  </dialog>
</article></section>

<section class="view" id="view-system"><div class="page-head"><div><p class="eyebrow">GERÄT</p><h1>System</h1><p class="lede">WLAN einrichten, Status prüfen und Firmware aktualisieren.</p></div></div><div class="grid"><article class="card"><div class="card-head"><div><p class="eyebrow">VERBINDUNG</p><h2>WLAN</h2></div><span class="glyph" aria-hidden="true">⌁</span></div><p>WLAN-Zugangsdaten werden über das Setupportal eingerichtet.</p><a class="primary" style="display:inline-flex;align-items:center;text-decoration:none" href="/wifi">WLAN einrichten</a></article><article class="card"><div class="card-head"><div><p class="eyebrow">WARTUNG</p><h2>Firmware</h2></div><span class="glyph" aria-hidden="true">↥</span></div><p>Lokale .bin-Firmwaredatei installieren. Das Gerät startet danach neu.</p><form id="otaForm"><label for="firmwareFile">Firmwaredatei</label><input class="file" id="firmwareFile" name="firmware" type="file" accept=".bin,application/octet-stream" required><div class="actions" style="margin-top:14px"><button class="primary" id="otaButton" type="submit">Firmware installieren</button></div><div class="progress" id="otaProgress" aria-hidden="true"><i id="otaBar"></i></div><p class="feedback" id="otaFeedback" role="status" aria-live="polite"></p></form></article><article class="card wide"><div class="card-head"><h2>Verbindungen</h2><span class="badge" id="systemBadge">Wird geprüft</span></div><div class="stat-grid"><div class="stat"><span>WLAN</span><strong id="systemWifi">–</strong></div><div class="stat"><span>IP-Adresse</span><strong id="systemIp">–</strong></div><div class="stat"><span>PN532</span><strong id="systemNfc">–</strong></div></div></article><article class="card wide"><div class="card-head"><div><p class="eyebrow">FEHLERANALYSE</p><h2>CYD-Bildschirmfoto</h2></div><span class="glyph" aria-hidden="true">▣</span></div><p>Aktuellen Displayinhalt über WLAN erfassen. Das Bild kann als PNG gespeichert oder auf dem Smartphone per Teilen-Menü oder langem Druck auf das Bild in Fotos übernommen werden.</p><div class="actions"><button class="primary" id="screenShotButton" type="button">Bildschirm abrufen</button><button class="secondary" id="screenShotSave" type="button" disabled>PNG speichern</button><button class="secondary" id="screenShotShare" type="button" disabled>Teilen / Fotos</button></div><p class="feedback" id="screenShotFeedback" role="status" aria-live="polite"></p><img id="screenShotImage" alt="Aktueller BoxRFID Touch Bildschirm" hidden style="width:min(100%,640px);height:auto;display:block;margin-top:12px;border:1px solid var(--stroke);border-radius:12px;background:#08111b"></article></div></section>
</div></main>
<nav class="mobile-nav" aria-label="Hauptnavigation mobil"><button data-view="overview" aria-current="page"><span class="ico">⌂</span>Übersicht</button><button data-view="read"><span class="ico">⌕</span>Lesen</button><button data-view="write"><span class="ico">✎</span>Schreiben</button><button data-view="u1"><span class="ico">▣</span>U1</button><button data-view="spoolman"><span class="ico">◉</span>Spoolman</button><button data-view="system"><span class="ico">⚙</span>System</button><button data-view="settings"><span class="ico">☷</span>Einstellungen</button></nav>
<script>
(()=>{const card=document.createElement('article');card.className='card wide';card.innerHTML='<div class="card-head"><h2 id="logTitle"></h2></div><p id="logDescription"></p><div class="actions"><button class="primary" id="logToggle"></button><button class="secondary" id="logClear"></button></div><pre id="logOutput" style="background:#08151f;border:1px solid #20394b;border-radius:12px;padding:12px;max-height:300px;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere"></pre>';document.querySelector('#view-system .grid').appendChild(card);let lang=1,enabled=false;const words=[['Protokoll','Protokollierung auf dem Gerät aktivieren. Ältere Einträge werden bei vollem Speicher entfernt.','Log aktivieren','Log deaktivieren','Log leeren'],['Log','Enable logging on the device. Old entries are removed when the buffer is full.','Enable log','Disable log','Clear log'],['Journal','Activer le journal sur l’appareil. Les anciennes entrées sont supprimées lorsque la mémoire est pleine.','Activer','Désactiver','Effacer']];function labels(){let t=words[lang]||words[1];document.getElementById('logTitle').textContent=t[0];document.getElementById('logDescription').textContent=t[1];document.getElementById('logToggle').textContent=t[enabled?3:2];document.getElementById('logClear').textContent=t[4]}async function refresh(){try{const d=await(await fetch('/api/log',{cache:'no-store'})).json();enabled=d.enabled;const out=document.getElementById('logOutput');if(out.textContent!==d.text){out.textContent=d.text;out.scrollTop=out.scrollHeight}labels()}catch(e){}}async function change(action){await fetch('/api/log',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'action='+action});await refresh()}document.getElementById('logToggle').onclick=()=>change(enabled?'disable':'enable');document.getElementById('logClear').onclick=()=>change('clear');fetch('/api/settings').then(r=>r.json()).then(d=>{lang=Number(d.language);labels()}).catch(()=>{});labels();refresh();setInterval(()=>{if(document.getElementById('view-system').classList.contains('active'))refresh()},2000)})();
(()=>{'use strict';const names={overview:"Übersicht",read:"Tag lesen",write:"Tag schreiben",u1:"U1 Toolheads",spoolman:"Spoolman",system:"System",settings:"Einstellungen"};let webLanguage=1;const dictionaries=[{},{"Übersicht":"Overview","Tag lesen":"Read tag","Tag schreiben":"Write tag","U1 Toolheads":"U1 toolheads","Einstellungen":"Settings","FILAMENT CONTROL":"FILAMENT CONTROL","Alles im Blick.":"Everything at a glance.","Tags lesen, beschreiben und an den Snapmaker U1 senden.":"Read and write tags, then send data to the Snapmaker U1.","Gerätestatus":"Device status","Aktualisieren":"Refresh","QIDI und OpenSpool automatisch erkennen und Daten prüfen.":"Automatically detect QIDI and OpenSpool tags and inspect their data.","Scan öffnen":"Open scanner","Schreibablauf folgt":"Writing flow coming later","U1-Anbindung folgt":"U1 connection coming later","Spoolman-Anbindung folgt":"Spoolman connection coming later","WLAN":"Wi-Fi","IP-Adresse":"IP address","NFC-Leser":"NFC reader","TAG VERWALTUNG":"TAG MANAGEMENT","BEREIT ZUM SCANNEN":"READY TO SCAN","Tag an den Leser halten":"Hold a tag near the reader","Der Scan wartet bis zu fünf Sekunden auf einen Tag.":"The scan waits up to five seconds for a tag.","Scan starten":"Start scan","Erkannte Tagdaten":"Recognized tag data","Hersteller":"Manufacturer","Material":"Material","Variante":"Variant","Farbe":"Color","TAG ERSTELLEN":"CREATE TAG","Zielformat":"Target format","Datenquelle":"Data source","DRUCKER":"PRINTER","INVENTAR":"INVENTORY","GERÄT":"DEVICE","WLAN einrichten":"Set up Wi-Fi","WARTUNG":"MAINTENANCE","Firmware":"Firmware","Firmwaredatei":"Firmware file","Datei auswählen":"Choose file","Firmware installieren":"Install firmware","Verbindungen":"Connections","WLAN verbunden":"Wi-Fi connected","WLAN Setup":"Wi-Fi setup","PN532 bereit":"PN532 ready","PN532 nicht gefunden":"PN532 not found","CYD-Bildschirmfoto":"CYD screenshot","Bildschirm abrufen":"Capture screen","PNG speichern":"Save PNG","Teilen / Fotos":"Share / Photos","Sprache und Verhalten von BoxRFID festlegen.":"Set BoxRFID language and behavior.","Allgemein":"General","Sprache":"Language","Gilt für Touchdisplay und Webinterface.":"Applies to the touch display and web interface.","Tag automatisch lesen":"Read tags automatically","Tags am Startbildschirm automatisch erkennen.":"Automatically detect tags on the home screen.","Tag-Details anzeigen":"Show tag details","Zusätzliche Informationen nach dem Lesen anbieten.":"Offer additional information after reading.","Rohdaten anzeigen":"Show raw data","JSON-Inhalt des Tags in den Details anzeigen.":"Show the tag JSON in the details.","Einstellungen speichern":"Save settings","Nicht angegeben":"Not specified","Tag wird gesucht. Bitte an den PN532 halten …":"Searching for a tag. Hold it near the PN532 …","Tag erkannt und Daten gelesen.":"Tag recognized and data read.","Scan fehlgeschlagen.":"Scan failed.","Wird geprüft":"Checking","Gerät bereit":"Device ready","PN532 prüfen":"Check PN532","Firmware wird übertragen …":"Uploading firmware …","Firmware übertragen; Gerät startet neu.":"Firmware uploaded; device is restarting.","Firmwareupdate fehlgeschlagen.":"Firmware update failed.","Verbindung beim Firmwareupload verloren.":"Connection lost during firmware upload.","Filament Control":"Filament Control","System":"System","Spoolman":"Spoolman","Lesen":"Read","Schreiben":"Write","NFC":"NFC","SNAPMAKER":"SNAPMAKER","Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.":"The writing flow is not available yet. No tag will be written.","Manuelle Auswahl · gelesener Tag · Spoolman":"Manual selection · read tag · Spoolman","WLAN-Zugangsdaten werden über das Setupportal eingerichtet.":"Set up Wi-Fi credentials in the setup portal.","Upload: ":"Upload: ","Gerät nicht erreichbar":"Device is unreachable","WLAN wird geprüft":"Checking Wi-Fi","Nicht verbunden":"Not connected","Setupmodus":"Setup mode","Bereit":"Ready","Nicht gefunden":"Not found","Gerät bereit":"Device ready","PN532 prüfen":"Check PN532","Gespeichert.":"Saved.","Speichern fehlgeschlagen.":"Could not save settings."},{"Übersicht":"Vue d’ensemble","Tag lesen":"Lire le tag","Tag schreiben":"Écrire le tag","U1 Toolheads":"Têtes U1","Einstellungen":"Paramètres","FILAMENT CONTROL":"GESTION DU FILAMENT","Alles im Blick.":"Tout en un coup d’œil.","Tags lesen, beschreiben und an den Snapmaker U1 senden.":"Lire et écrire les tags, puis envoyer les données au Snapmaker U1.","Gerätestatus":"État de l’appareil","Aktualisieren":"Actualiser","QIDI und OpenSpool automatisch erkennen und Daten prüfen.":"Détecter automatiquement les tags QIDI et OpenSpool.","Scan öffnen":"Lancer la lecture","Schreibablauf folgt":"Écriture bientôt disponible","U1-Anbindung folgt":"Connexion U1 bientôt disponible","Spoolman-Anbindung folgt":"Connexion Spoolman bientôt disponible","WLAN":"Wi-Fi","IP-Adresse":"Adresse IP","NFC-Leser":"Lecteur NFC","TAG VERWALTUNG":"GESTION DES TAGS","BEREIT ZUM SCANNEN":"PRÊT À LIRE","Tag an den Leser halten":"Approchez le tag du lecteur","Der Scan wartet bis zu fünf Sekunden auf einen Tag.":"La lecture attend un tag pendant cinq secondes au maximum.","Scan starten":"Lancer la lecture","Erkannte Tagdaten":"Données du tag reconnu","Hersteller":"Fabricant","Material":"Matériau","Variante":"Variante","Farbe":"Couleur","TAG ERSTELLEN":"CRÉER UN TAG","Zielformat":"Format cible","Datenquelle":"Source des données","DRUCKER":"IMPRIMANTE","INVENTAR":"INVENTAIRE","GERÄT":"APPAREIL","WLAN einrichten":"Configurer le Wi-Fi","WARTUNG":"MAINTENANCE","Firmware":"Micrologiciel","Firmwaredatei":"Fichier du micrologiciel","Datei auswählen":"Choisir un fichier","Firmware installieren":"Installer le micrologiciel","Verbindungen":"Connexions","WLAN verbunden":"Wi-Fi connecté","WLAN Setup":"Configuration Wi-Fi","PN532 bereit":"PN532 prêt","PN532 nicht gefunden":"PN532 introuvable","CYD-Bildschirmfoto":"Capture d’écran CYD","Bildschirm abrufen":"Capturer l’écran","PNG speichern":"Enregistrer PNG","Teilen / Fotos":"Partager / Photos","Sprache und Verhalten von BoxRFID festlegen.":"Définir la langue et le comportement de BoxRFID.","Allgemein":"Général","Sprache":"Langue","Gilt für Touchdisplay und Webinterface.":"S’applique à l’écran tactile et à l’interface Web.","Tag automatisch lesen":"Lire les tags automatiquement","Tags am Startbildschirm automatisch erkennen.":"Détecter les tags depuis l’écran d’accueil.","Tag-Details anzeigen":"Afficher les détails du tag","Zusätzliche Informationen nach dem Lesen anbieten.":"Afficher plus d’informations après la lecture.","Rohdaten anzeigen":"Afficher les données brutes","JSON-Inhalt des Tags in den Details anzeigen.":"Afficher le JSON du tag dans les détails.","Einstellungen speichern":"Enregistrer les paramètres","Nicht angegeben":"Non renseigné","Tag wird gesucht. Bitte an den PN532 halten …":"Recherche du tag. Approchez-le du PN532 …","Tag erkannt und Daten gelesen.":"Tag reconnu et données lues.","Scan fehlgeschlagen.":"Échec de la lecture.","Wird geprüft":"Vérification","Gerät bereit":"Appareil prêt","PN532 prüfen":"Vérifier le PN532","Firmware wird übertragen …":"Transfert du micrologiciel …","Firmware übertragen; Gerät startet neu.":"Micrologiciel transféré ; redémarrage.","Firmwareupdate fehlgeschlagen.":"Échec de la mise à jour.","Verbindung beim Firmwareupload verloren.":"Connexion perdue pendant le transfert.","Filament Control":"Gestion du filament","System":"Système","Spoolman":"Spoolman","Lesen":"Lire","Schreiben":"Écrire","NFC":"NFC","SNAPMAKER":"SNAPMAKER","Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.":"L’écriture n’est pas encore disponible. Aucun tag ne sera écrit.","Manuelle Auswahl · gelesener Tag · Spoolman":"Sélection manuelle · tag lu · Spoolman","WLAN-Zugangsdaten werden über das Setupportal eingerichtet.":"Configurez le Wi-Fi depuis le portail de configuration.","Upload: ":"Transfert : ","Gerät nicht erreichbar":"Appareil inaccessible","WLAN wird geprüft":"Vérification du Wi-Fi","Nicht verbunden":"Non connecté","Setupmodus":"Configuration","Bereit":"Prêt","Nicht gefunden":"Introuvable","Gerät bereit":"Appareil prêt","PN532 prüfen":"Vérifier le PN532","Gespeichert.":"Enregistré.","Speichern fehlgeschlagen.":"Échec de l’enregistrement."}];Object.assign(dictionaries[1],{"BoxRFID · Filament Control":"BoxRFID · Filament Control","QIDI, OpenSpool Standard und Extended.":"QIDI, OpenSpool Standard and Extended.","Filamentdaten einem Toolhead zuweisen.":"Assign filament data to a toolhead.","Spulen suchen und Tagdaten daraus übernehmen.":"Find spools and use their data for tags.","Lege einen Tag an den PN532. Format und Filamentdaten werden erkannt, soweit das Tagformat unterstützt wird.":"Place a tag on the PN532. Its format and filament data are detected when supported.","Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.":"The writing flow is not available yet. No tag will be written.","Schreibprofile für QIDI und OpenSpool Standard/Extended werden aufgebaut.":"Write profiles for QIDI and OpenSpool Standard/Extended are being prepared.","Die U1-Verbindung und das Senden sind noch nicht verfügbar. Es werden keine Druckerdaten übertragen.":"The U1 connection and sending are not available yet. No printer data is sent.","Wird später verbunden":"Will be connected later","Spoolman-Daten sollen später als Quelle für QIDI- und OpenSpool-Tags dienen.":"Spoolman data will later be available as a source for QIDI and OpenSpool tags.","Spoolman ist noch nicht verbunden. Die Einrichtung und Tagzuordnung sind in Planung.":"Spoolman is not connected yet. Setup and tag assignment are planned.","Serververbindung":"Server connection","Serveradresse und Verbindungstest":"Server address and connection test","Tagdaten übernehmen":"Use tag data","Filament auswählen und Zielformat prüfen":"Select filament and check target format","WLAN-Zugangsdaten werden über das Setupportal eingerichtet.":"Set up Wi-Fi credentials in the setup portal.","Lokale .bin-Firmwaredatei installieren. Das Gerät startet danach neu.":"Install a local .bin firmware file. The device restarts afterward.","Aktuellen Displayinhalt über WLAN erfassen. Das Bild kann als PNG gespeichert oder auf dem Smartphone per Teilen-Menü oder langem Druck auf das Bild in Fotos übernommen werden.":"Capture the current display over Wi-Fi. Save it as PNG or use the phone share menu to save it to Photos.","NFC":"NFC","SNAPMAKER":"SNAPMAKER","Lesen":"Read","Schreiben":"Write"});Object.assign(dictionaries[2],{"BoxRFID · Filament Control":"BoxRFID · Gestion du filament","QIDI, OpenSpool Standard und Extended.":"QIDI, OpenSpool Standard et Extended.","Filamentdaten einem Toolhead zuweisen.":"Affecter les données du filament à un toolhead.","Spulen suchen und Tagdaten daraus übernehmen.":"Rechercher des bobines et utiliser leurs données pour les tags.","Lege einen Tag an den PN532. Format und Filamentdaten werden erkannt, soweit das Tagformat unterstützt wird.":"Placez un tag sur le PN532. Son format et ses données sont détectés si le format est pris en charge.","Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.":"L’écriture n’est pas encore disponible. Aucun tag ne sera écrit.","Schreibprofile für QIDI und OpenSpool Standard/Extended werden aufgebaut.":"Les profils QIDI et OpenSpool Standard/Extended sont en préparation.","Die U1-Verbindung und das Senden sind noch nicht verfügbar. Es werden keine Druckerdaten übertragen.":"La connexion U1 et l’envoi ne sont pas encore disponibles. Aucune donnée ne sera envoyée.","Wird später verbunden":"Sera connecté ultérieurement","Spoolman-Daten sollen später als Quelle für QIDI- und OpenSpool-Tags dienen.":"Les données Spoolman pourront alimenter les tags QIDI et OpenSpool.","Spoolman ist noch nicht verbunden. Die Einrichtung und Tagzuordnung sind in Planung.":"Spoolman n’est pas encore connecté. Sa configuration et l’affectation des tags sont prévues.","Serververbindung":"Connexion au serveur","Serveradresse und Verbindungstest":"Adresse du serveur et test de connexion","Tagdaten übernehmen":"Utiliser les données du tag","Filament auswählen und Zielformat prüfen":"Choisir un filament et vérifier le format cible","WLAN-Zugangsdaten werden über das Setupportal eingerichtet.":"Configurez le Wi-Fi depuis le portail de configuration.","Lokale .bin-Firmwaredatei installieren. Das Gerät startet danach neu.":"Installer un fichier .bin local. L’appareil redémarre ensuite.","Aktuellen Displayinhalt über WLAN erfassen. Das Bild kann als PNG gespeichert oder auf dem Smartphone per Teilen-Menü oder langem Druck auf das Bild in Fotos übernommen werden.":"Capturez l’écran via Wi-Fi. Enregistrez-le en PNG ou utilisez le menu de partage du téléphone pour l’ajouter aux photos.","NFC":"NFC","SNAPMAKER":"SNAPMAKER","Lesen":"Lire","Schreiben":"Écrire"});Object.assign(dictionaries[1],{"CYD · 320 × 240":"CYD · 320 × 240","PN532":"PN532","Gerätestatus wird geladen":"Loading device status","Erkannt":"Recognized","UID":"UID","Format":"Format","QIDI · OpenSpool Standard · OpenSpool Extended":"QIDI · OpenSpool Standard · OpenSpool Extended","In Planung":"Planned","Tagdaten an einen Snapmaker U1 Toolhead senden.":"Send tag data to a Snapmaker U1 toolhead.","Toolhead A1":"Toolhead A1","Toolhead A2":"Toolhead A2","Toolhead A3":"Toolhead A3","Toolhead A4":"Toolhead A4","WLAN einrichten, Status prüfen und Firmware aktualisieren.":"Set up Wi-Fi, check status and update firmware.","VERBINDUNG":"CONNECTION","FEHLERANALYSE":"TROUBLESHOOTING","U1":"U1"});Object.assign(dictionaries[2],{"CYD · 320 × 240":"CYD · 320 × 240","PN532":"PN532","Gerätestatus wird geladen":"Chargement de l’état de l’appareil","Erkannt":"Reconnu","UID":"UID","Format":"Format","QIDI · OpenSpool Standard · OpenSpool Extended":"QIDI · OpenSpool Standard · OpenSpool Extended","In Planung":"Prévu","Tagdaten an einen Snapmaker U1 Toolhead senden.":"Envoyer les données au toolhead Snapmaker U1.","Toolhead A1":"Tête A1","Toolhead A2":"Tête A2","Toolhead A3":"Tête A3","Toolhead A4":"Tête A4","WLAN einrichten, Status prüfen und Firmware aktualisieren.":"Configurer le Wi-Fi, vérifier l’état et mettre à jour le micrologiciel.","VERBINDUNG":"CONNEXION","FEHLERANALYSE":"DIAGNOSTIC","U1":"U1"});Object.assign(dictionaries[1],{"Allgemein":"General","Helligkeit":"Brightness","Kontrast":"Contrast","Inaktivität":"Inactivity","Gedimmte Helligkeit":"Dimmed brightness","OpenSpool-Felder":"OpenSpool fields","Düse":"Nozzle","Druckbett":"Bed","Gewicht":"Weight","Durchmesser":"Diameter","Weitere Farben":"Additional colors","Display zurücksetzen":"Reset display","OpenSpool Durchmesser":"OpenSpool diameter"});Object.assign(dictionaries[2],{"Allgemein":"Général","Helligkeit":"Luminosité","Kontrast":"Contraste","Inaktivität":"Inactivité","Gedimmte Helligkeit":"Luminosité réduite","OpenSpool-Felder":"Champs OpenSpool","Düse":"Buse","Druckbett":"Plateau","Gewicht":"Poids","Durchmesser":"Diamètre","Weitere Farben":"Couleurs supplémentaires","Display zurücksetzen":"Réinitialiser l’écran","OpenSpool Durchmesser":"Diamètre OpenSpool"});Object.assign(dictionaries[1],{"Tag":"Tag","Display":"Display","Dimmen aktivieren":"Enable dimming","Tag Info ausblenden":"Hide tag info","Ausblenden nach":"Hide after","Nie":"Never"});Object.assign(dictionaries[2],{"Tag":"Tag","Display":"Écran","Dimmen aktivieren":"Activer la réduction","Tag Info ausblenden":"Masquer les infos du tag","Ausblenden nach":"Masquer après","Nie":"Jamais"});function tw(s){return (dictionaries[webLanguage]||{})[s]||s}const views=[...document.querySelectorAll(".view")],navButtons=[...document.querySelectorAll("[data-view]")];function applyLanguage(code){webLanguage=Number(code);document.documentElement.lang=webLanguage===0?"de":webLanguage===2?"fr":"en";const walker=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);let node;while(node=walker.nextNode()){if(node.parentElement.closest("script,#catalogPanel,[data-key],#sdSummary,#sdStatus,#cfgStatus,#qidiCatalogInfo"))continue;if(node.__baseText===undefined)node.__baseText=node.nodeValue;const raw=node.__baseText,match=raw.match(/^(\s*)([\s\S]*?)(\s*)$/);if(match)node.nodeValue=match[1]+tw(match[2])+match[3]}localizeCatalog();const active=document.querySelector(".nav [aria-current=page]");if(active)document.getElementById("crumb").textContent=tw(names[active.dataset.view]||"Übersicht")}function show(id){if(!names[id])return;views.forEach(v=>v.classList.toggle("active",v.id==="view-"+id));navButtons.forEach(b=>{if(b.dataset.view===id)b.setAttribute("aria-current","page");else b.removeAttribute("aria-current")});document.getElementById("crumb").textContent=names[id];applyLanguage(webLanguage);history.replaceState(null,"","#"+id);window.scrollTo({top:0,behavior:"smooth"})}navButtons.forEach(b=>b.addEventListener("click",()=>show(b.dataset.view)));document.querySelectorAll("[data-go]").forEach(b=>b.addEventListener("click",()=>show(b.dataset.go)));const val=x=>x==null||x===""?"Nicht angegeben":String(x);let lastDimTimeout="2",lastHideSeconds="5";function syncSettingControls(){const details=document.getElementById("settingDetails").checked,raw=document.getElementById("settingRaw");raw.disabled=!details;raw.closest("label").style.opacity=details?"1":".42";if(!details)raw.checked=false;const dim=document.getElementById("settingDimEnabled").checked,dimSelect=document.getElementById("settingDimTimeout");document.getElementById("settingDimPercent").disabled=!dim;document.getElementById("settingDimPercent").closest("label").style.opacity=dim?"1":".42";dimSelect.disabled=!dim;dimSelect.closest("label").style.opacity=dim?"1":".42";const hide=document.getElementById("settingHideTagEnabled").checked,seconds=document.getElementById("settingHideTagSeconds");seconds.disabled=!hide;seconds.closest("label").style.opacity=hide?"1":".42"}function loadSettings(){fetch("/api/settings",{cache:"no-store"}).then(r=>r.json()).then(d=>{document.getElementById("languageSelect").value=String(d.language??1);document.getElementById("settingAutoRead").checked=!!d.autoRead;document.getElementById("settingDetails").checked=!!d.tagDetails;document.getElementById("settingRaw").checked=!!d.rawDetails;document.getElementById("settingBrightness").value=String(d.brightness??100);document.getElementById("settingContrast").value=String(d.contrast??50);document.getElementById("brightnessValue").value=String(d.brightness??100)+"%";document.getElementById("contrastValue").value=String(d.contrast??50)+"%";document.getElementById("settingDimEnabled").checked=d.dimEnabled!==false;lastDimTimeout=String(d.dimDuration??(d.dimTimeout===7?2:d.dimTimeout??2));document.getElementById("settingDimTimeout").value=d.dimEnabled===false?"7":lastDimTimeout;document.getElementById("settingDimPercent").value=String(d.dimPercent??10);document.getElementById("settingHideTagEnabled").checked=d.hideTagEnabled!==false;lastHideSeconds=String(d.hideTagDuration??(d.hideTagSeconds===0?5:d.hideTagSeconds??5));document.getElementById("settingHideTagSeconds").value=d.hideTagEnabled===false?"0":lastHideSeconds;document.querySelectorAll(".osField").forEach(x=>x.checked=!!((d.openSpoolFields??7)&Number(x.value)));document.getElementById("settingDiameter").value=d.diameter||"1.75";syncSettingControls();acceptLabels(d)}).catch(()=>{el("settingsFeedback").textContent=tw("Gerät nicht erreichbar")})}function status(){fetch('/api/status',{cache:'no-store'}).then(r=>{if(!r.ok)throw Error('HTTP '+r.status);return r.json()}).then(d=>{const connected=d.wifi==='connected',nfc=Boolean(d.pn532);document.getElementById('wifiLed').className='led '+(connected?'online':'offline');document.getElementById('wifiText').textContent=connected?'WLAN verbunden':'WLAN Setup';document.getElementById('nfcLed').className='led '+(nfc?'online':'offline');document.getElementById('nfcText').textContent=nfc?'PN532 bereit':'PN532 nicht gefunden';[['statusWifi',connected?'Verbunden':'Nicht verbunden'],['statusIp',d.ip||'Nicht verfügbar'],['statusNfc',nfc?'Bereit':'Nicht gefunden'],['systemWifi',connected?'Verbunden':'Setupmodus'],['systemIp',d.ip||'Nicht verfügbar'],['systemNfc',nfc?'Bereit':'Nicht gefunden']].forEach(([id,t])=>document.getElementById(id).textContent=t);const badge=document.getElementById('overviewBadge');badge.textContent=connected&&nfc?'Gerät bereit':(!nfc?'PN532 prüfen':'WLAN einrichten');badge.className='badge '+(connected&&nfc?'good':'warn');const sb=document.getElementById('systemBadge');sb.textContent=connected?'WLAN verbunden':'WLAN Setup';sb.className='badge '+(connected?'good':'warn');applyLanguage(webLanguage)}).catch(()=>{document.getElementById('overviewBadge').textContent='Gerät nicht erreichbar';document.getElementById('overviewBadge').className='badge warn';applyLanguage(webLanguage)})}document.getElementById('refreshStatus').addEventListener('click',status);document.getElementById('scanButton').addEventListener('click',async e=>{const b=e.currentTarget,fb=document.getElementById('scanFeedback'),result=document.getElementById('scanResult');b.disabled=true;fb.className='feedback';fb.textContent='Tag wird gesucht. Bitte an den PN532 halten …';result.classList.remove('show');try{const r=await fetch('/api/scan',{cache:'no-store'}),d=await r.json();if(!r.ok)throw Error(d.error||'Scan fehlgeschlagen');[['tagUid',d.uid],['tagType',d.type],['tagBrand',d.brand],['tagMaterial',d.material],['tagSubtype',d.subtype]].forEach(([id,v])=>document.getElementById(id).textContent=val(v));const rawHex=d.colorHex==null?'':String(d.colorHex);const hex=/^#?[0-9a-f]{6}$/i.test(rawHex)?(rawHex.startsWith('#')?rawHex:'#'+rawHex):'#555';document.getElementById('tagSwatch').style.backgroundColor=hex;document.getElementById('tagColor').textContent=d.colorName||'–';document.getElementById('tagColorHex').textContent=rawHex?(rawHex.startsWith('#')?rawHex:'#'+rawHex):'–';document.getElementById('tagFormat').textContent=d.type||'Tag erkannt';[['tagBrand',d.brand],['tagMaterial',d.material],['tagSubtype',d.subtype]].forEach(([id,v])=>{const el=document.getElementById(id).closest('.field');el.hidden=v==null||v==='';});document.getElementById('tagType').closest('.field').hidden=false;result.classList.add('show');fb.className='feedback ok';fb.textContent='Tag erkannt und Daten gelesen.';applyLanguage(webLanguage)}catch(err){fb.className='feedback error';fb.textContent=err.message||'Scan fehlgeschlagen.';applyLanguage(webLanguage)}finally{b.disabled=false}});document.getElementById('otaForm').addEventListener('submit',e=>{e.preventDefault();const file=document.getElementById('firmwareFile').files[0],fb=document.getElementById('otaFeedback'),button=document.getElementById('otaButton'),progress=document.getElementById('otaProgress'),bar=document.getElementById('otaBar');if(!file)return;const x=new XMLHttpRequest();button.disabled=true;fb.className='feedback';fb.textContent='Firmware wird übertragen …';progress.classList.add('show');let pending=0,painted=0;bar.style.width="0%";
x.upload.onprogress=ev=>{if(ev.lengthComputable)pending=Math.min(99,Math.round(ev.loaded/ev.total*100))};
const paintTimer=setInterval(()=>{
  if(painted===pending)return;
  painted=pending;bar.style.width=painted+'%';fb.textContent=painted>=99?(['Daten übertragen · Gerät schreibt Firmware …','Data transferred · Device is writing firmware …','Données transférées · Écriture du firmware …'][webLanguage]||'Firmware wird geschrieben …'):tw('Upload: ')+painted+' %';
},333);
x.onloadend=()=>clearInterval(paintTimer);
x.onload=()=>{fb.className='feedback '+(x.status>=200&&x.status<300?'ok':'error');if(x.status>=200&&x.status<300){bar.style.width='100%';}fb.textContent=x.responseText|| (x.status>=200&&x.status<300?'Firmware übertragen; Gerät startet neu.':'Firmwareupdate fehlgeschlagen.');if(x.status<200||x.status>=300)button.disabled=false;else{fb.textContent='Firmware installiert. Gerät startet neu …';setTimeout(()=>location.reload(),1800)}applyLanguage(webLanguage)};x.onerror=()=>{fb.className='feedback error';fb.textContent='Verbindung beim Firmwareupload verloren.';button.disabled=false;applyLanguage(webLanguage)};x.ontimeout=()=>{fb.className='feedback error';fb.textContent='Firmwareupload nach drei Minuten abgebrochen.';button.disabled=false;applyLanguage(webLanguage)};x.timeout=480000;x.open('POST','/update');x.setRequestHeader('Content-Type','application/octet-stream');x.send(file)});const shotButton=document.getElementById('screenShotButton'),shotSave=document.getElementById('screenShotSave'),shotShare=document.getElementById('screenShotShare'),shotImage=document.getElementById('screenShotImage'),shotFeedback=document.getElementById('screenShotFeedback');let shotPng=null,shotUrl=null,shotName='boxrfid-display.png';function shotDownload(){if(!shotPng)return;const a=document.createElement('a');a.href=shotUrl;a.download=shotName;document.body.appendChild(a);a.click();a.remove()}shotButton.addEventListener('click',async()=>{shotButton.disabled=true;shotFeedback.className='feedback';shotFeedback.textContent='Display wird erfasst und als PNG vorbereitet …';try{const r=await fetch('/api/screenshot.bmp?ts='+Date.now(),{cache:'no-store'});if(!r.ok){const d=await r.json().catch(()=>({}));throw Error(d.error||'Bildschirmfoto fehlgeschlagen')}const bmp=await createImageBitmap(await r.blob()),canvas=document.createElement('canvas');canvas.width=bmp.width;canvas.height=bmp.height;canvas.getContext('2d').drawImage(bmp,0,0);shotPng=await new Promise((resolve,reject)=>canvas.toBlob(b=>b?resolve(b):reject(Error('PNG konnte nicht erstellt werden')),'image/png'));bmp.close();if(shotUrl)URL.revokeObjectURL(shotUrl);shotUrl=URL.createObjectURL(shotPng);shotName='boxrfid-display-'+new Date().toISOString().replace(/[:.]/g,'-')+'.png';shotImage.src=shotUrl;shotImage.hidden=false;shotSave.disabled=false;shotShare.disabled=false;shotFeedback.className='feedback ok';shotFeedback.textContent='Bildschirmfoto bereit. PNG-Größe: '+Math.round(shotPng.size/1024)+' KB.'}catch(err){shotFeedback.className='feedback error';shotFeedback.textContent=err.message||'Bildschirmfoto fehlgeschlagen.'}finally{shotButton.disabled=false;applyLanguage(webLanguage)}});shotSave.addEventListener('click',shotDownload);shotShare.addEventListener('click',async()=>{if(!shotPng)return;if(!(navigator.share&&navigator.canShare)){shotFeedback.className='feedback';shotFeedback.textContent='Auf dem Bild lange drücken und „In Fotos sichern“ wählen. Alternativ PNG speichern.';shotImage.scrollIntoView({behavior:'smooth',block:'center'});return}try{const file=new File([shotPng],shotName,{type:'image/png'});if(!navigator.canShare({files:[file]}))throw Error('PNG-Teilen wird hier nicht unterstützt');await navigator.share({files:[file],title:'BoxRFID Touch Bildschirmfoto'});shotFeedback.textContent='Teilen abgeschlossen.'}catch(err){if(err.name!=='AbortError'){shotFeedback.className='feedback';shotFeedback.textContent='Auf dem Bild lange drücken und „In Fotos sichern“ wählen. Alternativ PNG speichern.';shotImage.scrollIntoView({behavior:'smooth',block:'center'})}}});document.getElementById("settingDetails").addEventListener("change",syncSettingControls);document.getElementById("settingDimTimeout").addEventListener("change",e=>{if(e.target.value==="7"){lastDimTimeout=String(document.getElementById("settingDimTimeout").dataset.last||lastDimTimeout);document.getElementById("settingDimEnabled").checked=false}else{lastDimTimeout=e.target.value;document.getElementById("settingDimEnabled").checked=true}syncSettingControls()});document.getElementById("settingDimEnabled").addEventListener("change",e=>{const select=document.getElementById("settingDimTimeout");if(e.target.checked&&select.value==="7")select.value=lastDimTimeout||"2";else if(!e.target.checked&&select.value!=="7"){lastDimTimeout=select.value;select.value="7"}syncSettingControls()});document.getElementById("settingHideTagSeconds").addEventListener("change",e=>{if(e.target.value==="0")document.getElementById("settingHideTagEnabled").checked=false;else{lastHideSeconds=e.target.value;document.getElementById("settingHideTagEnabled").checked=true}syncSettingControls()});document.getElementById("settingHideTagEnabled").addEventListener("change",e=>{const select=document.getElementById("settingHideTagSeconds");if(e.target.checked&&select.value==="0")select.value=lastHideSeconds||"5";else if(!e.target.checked&&select.value!=="0"){lastHideSeconds=select.value;select.value="0"}syncSettingControls()});document.getElementById("settingBrightness").addEventListener("input",e=>document.getElementById("brightnessValue").value=e.target.value+"%");document.getElementById("settingContrast").addEventListener("input",e=>document.getElementById("contrastValue").value=e.target.value+"%");document.getElementById("resetDisplay").addEventListener("click",()=>{document.getElementById("settingBrightness").value="100";document.getElementById("settingContrast").value="50";document.getElementById("brightnessValue").value="100%";document.getElementById("contrastValue").value="50%"});
const el=id=>document.getElementById(id);
const tabs=[...document.querySelectorAll('[data-settings-tab]')];
const kind=el('catalogKind'), search=el('catalogSearch'), catalog=el('catalogList'),
      editor=el('catalogEditor'), entryName=el('catalogName'), entryId=el('catalogId'),
      color=el('catalogColor'), hex=el('catalogHex'), file=el('cfgFile'), host=el('printerHost');
const formats={openspool:'CatalogOpenSpool'};
let format='', items=[], editing=-1, busy=false, qidiVerifiedAddress='';
function acceptLabels(data){
  const lang=Number(data.language??1);
  if(!data.labels||!data.labels.CatalogDefaults||!dictionaries[lang])throw Error();
  Object.assign(dictionaries[lang],data.labels);
  tabs.forEach(tab=>tab.disabled=busy);
  el('saveSettings').disabled=false;
  applyLanguage(lang);
}
function localizeCatalog(){
  if(!dictionaries[webLanguage]?.CatalogDefaults)return;
  document.querySelector('.settings-tabs').setAttribute('aria-label',tw('CatalogCategories'));
  kind.setAttribute('aria-label',tw('CatalogKind'));
  document.querySelectorAll('[data-key]').forEach(node=>{
    const value=tw(node.dataset.key);
    if(node.textContent!==value)node.textContent=value;
  });
  search.placeholder=tw(search.dataset.hint);
  search.setAttribute('aria-label',search.placeholder);
}
function catalogMessage(id,key,level=''){
  const node=el(id);
  node.className='feedback '+level;
  node.dataset.key=key;
  node.textContent=tw(key);
}
function lockCatalog(value){
  busy=value;
  for(const id of ['catalogControls','catalogSources','editorFields'])el(id).disabled=value;
  tabs.forEach(tab=>tab.disabled=value);
}
function renderList(){
  const q=search.value.trim().toLowerCase();
  const fragment=document.createDocumentFragment();
  items.forEach((item,index)=>{
    const code=(item.hex||'').toUpperCase();
    if(q&&![item.name,item.id??'',code].some(v=>String(v).toLowerCase().includes(q)))return;
    const row=document.createElement('li');
    row.className='catalog-row';
    if(code){
      const swatch=document.createElement('span');
      swatch.className='swatch';
      swatch.style.backgroundColor=code;
      row.append(swatch);
    }
    const name=document.createElement('strong');
    name.textContent=item.name;
    const info=document.createElement('small');
    info.textContent=[item.id==null?'':tw('CatalogId')+' '+item.id,code].filter(Boolean).join(' · ');
    if(info.textContent)name.append(info);
    const actions=document.createElement('div');
    actions.className='catalog-actions';
    for(const action of ['edit','delete']){
      const button=document.createElement('button');
      button.className=action==='edit'?'secondary':'quiet';
      button.dataset.key=action==='edit'?'CatalogEdit':'CatalogDelete';
      button.textContent=tw(button.dataset.key);
      button.addEventListener('click',()=>{
        if(action==='edit')openEditor(index);
        else if(confirm(tw('CatalogDeleteConfirm')+'\n'+item.name))changeList({action,index});
      });
      actions.append(button);
    }
    row.append(name,actions);
    fragment.append(row);
  });
  catalog.replaceChildren(fragment);
  el('catalogCount').textContent=q?catalog.childElementCount+' / '+items.length:items.length;
  el('catalogEmpty').hidden=!!catalog.childElementCount;
}
async function loadList(success=''){
  lockCatalog(true);
  search.value='';
  items=[];
  catalog.replaceChildren();
  el('catalogCount').textContent='';
  el('catalogEmpty').hidden=true;
  catalogMessage('catalogStatus','CatalogBusy');
  let loaded=false;
  try{
    const r=await fetch('/api/catalog?'+new URLSearchParams({format,kind:kind.value}),{cache:'no-store'});
    if(!r.ok)throw Error();
    const data=await r.json();
    if(!Array.isArray(data.items))throw Error();
    items=data.items;
    renderList();
    loaded=true;
    catalogMessage('catalogStatus',success,'ok');
  }catch{
    catalogMessage('catalogStatus','CatalogFailed','error');
  }finally{
    search.disabled=el('catalogAdd').disabled=el('catalogReset').disabled=!loaded;
    lockCatalog(false);
  }
}
function openEditor(index){
  editing=index;
  const item=items[index]||{};
  el('editorContext').textContent=tw(formats[format])+' · '+kind.selectedOptions[0].textContent;
  const key=index<0?'CatalogAdd':'CatalogEdit';
  el('editorHeading').dataset.key=key;
  el('editorHeading').textContent=tw(key);
  entryName.value=item.name||'';
  entryId.disabled=kind.value==='variants';
  entryId.closest('label').hidden=kind.value==='variants';
  entryId.value=item.id??'';
  entryId.min=kind.value==='manufacturers'?0:1;
  el('idLabel').textContent=tw({manufacturers:'ManufacturerId',materials:'MaterialId',colors:'ColorId'}[kind.value]||'');
  hex.disabled=el('colorFields').hidden=kind.value!=='colors';
  color.value=hex.value=item.hex||'#20D6CA';
  catalogMessage('editorStatus','');
  editor.showModal();
}
function jsonPost(data){
  return {method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)};
}
async function changeList(change){
  const statusId=editor.open?'editorStatus':'catalogStatus';
  lockCatalog(true);
  catalogMessage(statusId,'CatalogBusy');
  try{
    const response=await fetch('/api/catalog',jsonPost({format,kind:kind.value,...change}));
    if(!response.ok||response.redirected)throw Error();
  }catch{
    catalogMessage(statusId,'CatalogSaveFailed','error');
    lockCatalog(false);
    return;
  }
  if(editor.open)editor.close();
  await loadList('CatalogSaved');
}
el('catalogForm').onsubmit=e=>{
  e.preventDefault();
  const change={action:editing<0?'add':'edit',name:entryName.value.trim()};
  if(editing>=0)change.index=editing;
  if(!entryId.disabled)change.id=entryId.valueAsNumber;
  if(!hex.disabled)change.hex='#'+hex.value.replace(/^#/,'').toUpperCase();
  if(/[^\x20-\x7e\xc0-\xff]/.test(change.name))return catalogMessage('editorStatus','CatalogUnsupported','error');
  if(new TextEncoder().encode(change.name).length>47)return catalogMessage('editorStatus','CatalogTooLong','error');
  if(items.some((item,i)=>i!==editing&&(item.name.toLowerCase()===change.name.toLowerCase()||
    (change.id!=null&&item.id===change.id))))return catalogMessage('editorStatus','CatalogDuplicate','error');
  changeList(change);
};
editor.oncancel=e=>{if(busy)e.preventDefault()};
el('editorCancel').onclick=()=>editor.close();
color.oninput=()=>hex.value=color.value.toUpperCase();
hex.oninput=()=>{if(hex.validity.valid)color.value='#'+hex.value.replace(/^#/,'')};
el('catalogAdd').onclick=()=>openEditor(-1);
el('catalogRefresh').onclick=kind.onchange=()=>loadList();
document.querySelectorAll('.catalog-kind').forEach(button=>button.onclick=()=>{kind.value=button.dataset.kind;document.querySelectorAll('.catalog-kind').forEach(tab=>{const active=tab===button;tab.classList.toggle('active',active);tab.setAttribute('aria-selected',active?'true':'false')});loadList()});
kind.onchange=()=>{document.querySelectorAll('.catalog-kind').forEach(tab=>{const active=tab.dataset.kind===kind.value;tab.classList.toggle('active',active);tab.setAttribute('aria-selected',active?'true':'false')});loadList()};
search.oninput=renderList;
el('catalogReset').onclick=()=>{
  if(confirm(tw('CatalogResetConfirm')+'\n'+tw(formats[format])+' · '+kind.selectedOptions[0].textContent))changeList({action:'reset'});
};

const testPrinter=el('qidiTestButton'), downloadPrinter=el('qidiDownloadButton');
let savedHost='';
function syncImport(){
  el('fileForm').querySelector('button').disabled=!file.files.length||busy;
  el('resetQidiCatalog').disabled=busy;
  const current=host.value.trim();
  testPrinter.disabled=!current||busy;
  downloadPrinter.hidden=!current||current!==qidiVerifiedAddress;
  downloadPrinter.disabled=downloadPrinter.hidden||busy;
  el('qidiSavedBadge').hidden=!current||current!==savedHost;
}
function showSummary(d){
  const counts=tw('QidiCounts').split(' · ').map((name,i)=>[d.materials,d.colors,d.vendors][i]+' '+name);
  el('qidiCatalogInfo').textContent=[tw(d.factory?'CatalogDefaults':'CatalogImported'),...counts,d.storage].join(' · ');
  el('resetQidiCatalog').hidden=!!d.factory;
  savedHost=d.printerHost||'';
  if(!host.value)host.value=savedHost;
  syncImport();
}
async function loadQidiSummary(){
  try{
    const r=await fetch('/api/qidi/catalog',{cache:'no-store'});
    if(!r.ok)throw Error();
    showSummary(await r.json());
  }catch{el('qidiCatalogInfo').textContent=tw('CatalogFailed')}
}
async function requestJson(url,options){
  const response=await fetch(url,options), d=await response.json();
  if(!response.ok)throw Error((d.error||tw('CatalogImportFailed'))+(d.code?' ('+d.code+')':''));
  return d;
}
function feedback(id,text,level=''){
  const node=el(id);
  delete node.dataset.key;
  node.className='feedback '+level;
  node.textContent=text;
}
async function runImport(action,body){
  if(busy)return;
  lockCatalog(true);syncImport();feedback('cfgStatus',tw('CatalogBusy'));
  try{
    let data=await requestJson('/api/qidi/'+action,{method:'POST',body});
    while(data.job){
      await new Promise(resolve=>setTimeout(resolve,450));
      data=await requestJson('/api/qidi/printer/status?job='+data.job,{cache:'no-store'});
    }
    const test=action==='printer/test';
    if(test)host.value=qidiVerifiedAddress=data.printerHost;
    if(action==='upload')file.value='';
    showSummary(data);
    feedback('cfgStatus',tw(test?'QidiReachable':action==='reset'?'CatalogDefaults':'CatalogImported'),'ok');
  }catch(error){feedback('cfgStatus',error.message||tw('CatalogImportFailed'),'error')}
  finally{lockCatalog(false);syncImport()}
}
file.onchange=()=>{syncImport();feedback('cfgStatus','')};
host.oninput=()=>{qidiVerifiedAddress='';syncImport();feedback('cfgStatus','')};
el('fileForm').onsubmit=e=>{
  e.preventDefault();
  const cfg=file.files[0];
  if(!cfg||!cfg.size)return feedback('cfgStatus',tw('QidiMissing'),'error');
  if(cfg.size>24576)return feedback('cfgStatus',tw('QidiLimit'),'error');
  if(!confirm(tw('CatalogReplace')+'\n'+cfg.name))return;
  // Disabled form controls aren't included in FormData. Capture the file first.
  const body=new FormData();
  body.append('cfg',cfg,cfg.name);
  return runImport('upload',body);
};
testPrinter.onclick=()=>{
  qidiVerifiedAddress='';
  return runImport('printer/test',new URLSearchParams({url:host.value.trim()}));
};
downloadPrinter.onclick=()=>{
  if(host.value.trim()===qidiVerifiedAddress && confirm(tw('CatalogReplace')+'\n'+qidiVerifiedAddress))
    return runImport('printer/download',new URLSearchParams({url:qidiVerifiedAddress}));
};
el('resetQidiCatalog').onclick=()=>{
  if(confirm(tw('CatalogResetConfirm')+'\n'+tw('Qidi')))return runImport('reset');
};

let sdPath='/',sdOffset=0,sdToken='',sdPending=false;
function bytes(n){
  const units=['B','KiB','MiB','GiB','TiB'];
  let i=0;
  while(n>=1024&&i<4){i++;n/=1024}
  return n.toLocaleString(document.documentElement.lang,{maximumFractionDigits:2})+' '+units[i];
}
function sdRow(name,value,folder=false,modified=0){
  const row=document.createElement(folder?'button':'div');
  row.textContent=name;
  const detail=document.createElement('small');detail.textContent=(modified?new Date(modified*1000).toLocaleString(document.documentElement.lang,{dateStyle:'short',timeStyle:'short'})+' · ':'')+value;row.append(detail);
  if(folder)row.onclick=()=>loadSd((sdPath==='/'?'':sdPath)+'/'+name);
  el('sdEntries').append(row);
}
async function loadSd(path='/',offset=0,formatted=false){
  if(sdPending)return;
  sdPending=true;
  el('sdRefresh').disabled=el('sdFormat').disabled=el('sdSummary').hidden=true;
  feedback('sdStatus',tw('CatalogBusy'));
  try{
    const d=await requestJson('/api/sd?'+new URLSearchParams({path,offset}),{cache:'no-store'});
    sdToken=d.token;
    if(!d.present)return feedback('sdStatus',tw('SdMissing'));
    sdPath=path;sdOffset=offset;
    el('sdStats').replaceChildren();el('sdEntries').replaceChildren();
    const fields=[['SdCapacity',bytes(d.capacity)]];
    if(d.mounted&&d.total)fields.push(['SdUsed',bytes(d.used)],['SdFree',bytes(Math.max(0,d.total-d.used))]);
    for(const [key,value] of fields){
      const field=document.createElement('div');field.className='field';
      const label=document.createElement('span'),number=document.createElement('strong');
      label.textContent=tw(key);number.textContent=value;
      field.append(label,number);el('sdStats').append(field);
    }
    el('sdUsage').hidden=!d.total;el('sdUsage').value=d.total?100*d.used/d.total:0;
    el('sdDirectory').hidden=!d.mounted;
    el('sdPath').textContent=path;
    el('sdUp').hidden=path==='/';
    el('sdPrev').disabled=!offset;el('sdNext').disabled=!d.more;
    for(const f of d.entries||[])sdRow(f.name,f.dir?'›':bytes(f.size||0),f.dir,f.modified||0);
    if(!d.entries?.length)sdRow(tw('CatalogEmpty'),'');
    feedback('sdStatus',d.type+' · '+tw(!d.mounted?'SdUnformatted':formatted?'SdFormatted':'SdAvailable'),d.mounted?'ok':'');
    el('sdSummary').hidden=false;el('sdFormat').disabled=!sdToken;
  }catch(e){feedback('sdStatus',e.message||tw('SdFailure'),'error')}
  finally{sdPending=false;el('sdRefresh').disabled=false}
}
el('sdUp').onclick=()=>loadSd(sdPath.slice(0,sdPath.lastIndexOf('/'))||'/');
el('sdRefresh').onclick=()=>loadSd();
el('sdPrev').onclick=()=>loadSd(sdPath,Math.max(0,sdOffset-12));
el('sdNext').onclick=()=>loadSd(sdPath,sdOffset+12);
el('sdFormat').onclick=async()=>{
  if(sdPending||!sdToken||prompt(tw('SdWarning'))!=='FORMAT')return;
  sdPending=true;lockCatalog(true);
  el('sdSummary').hidden=el('sdRefresh').disabled=true;
  feedback('sdStatus',tw('SdWorking'));
  try{
    await requestJson('/api/sd/format',{method:'POST',headers:{'X-SD-Confirm':'FORMAT:'+sdToken}});
    sdPending=false;
    await loadSd('/',0,true);
  }catch{feedback('sdStatus',tw('SdFailure'),'error')}
  finally{el('sdRefresh').disabled=sdPending=false;lockCatalog(false);syncImport()}
};
tabs.forEach((tab,i)=>{
  const name=tab.dataset.settingsTab;
  const pane=document.querySelector('[data-settings-pane="'+name+'"]');
  tab.disabled=true;
  tab.id='tab-'+name;
  pane.id='pane-'+name;
  tab.setAttribute('aria-controls',pane.id);
  pane.setAttribute('role','tabpanel');
  pane.setAttribute('aria-labelledby',tab.id);
  tab.tabIndex=i?-1:0;
  tab.onclick=()=>{
    tabs.forEach(t=>{
      t.classList.toggle('active',t===tab);
      t.setAttribute('aria-selected',t===tab?'true':'false');
      t.tabIndex=t===tab?0:-1;
      el(t.getAttribute('aria-controls')).classList.toggle('active',t===tab);
    });
    el('saveSettings').parentElement.hidden=el('settingsFeedback').hidden=name==='qidi'||name==='sd';
    // QIDI lists are sourced only from the printer CFG. Keep the editable
    // catalog UI exclusive to OpenSpool so QIDI data cannot be customized here.
    el('catalogPanel').hidden=name!=='openspool';
    if(name==='qidi'){loadQidiSummary();return;}
    if(name==='sd'){loadSd();return;}
    if(name!=='openspool')return;
    format=name;
    el('catalogFormat').textContent=formats[name];
    loadList();
  };
  tab.onkeydown=e=>{
    const pos={ArrowLeft:i-1,ArrowRight:i+1,Home:0,End:tabs.length-1}[e.key];
    if(pos==null)return;
    e.preventDefault();
    const next=tabs[(pos+tabs.length)%tabs.length];
    next.focus();
    next.click();
  };
});
syncImport();
el('saveSettings').disabled=true;
document.getElementById("saveSettings").addEventListener("click",async()=>{const feedback=document.getElementById("settingsFeedback"),button=document.getElementById("saveSettings");syncSettingControls();button.disabled=true;feedback.textContent="";try{const response=await fetch("/api/settings",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify({language:Number(document.getElementById("languageSelect").value),autoRead:document.getElementById("settingAutoRead").checked,tagDetails:document.getElementById("settingDetails").checked,rawDetails:document.getElementById("settingRaw").checked,brightness:Number(document.getElementById("settingBrightness").value),contrast:Number(document.getElementById("settingContrast").value),dimEnabled:document.getElementById("settingDimEnabled").checked,dimTimeout:Number(document.getElementById("settingDimTimeout").value),dimPercent:Number(document.getElementById("settingDimPercent").value),hideTagEnabled:document.getElementById("settingHideTagEnabled").checked,hideTagSeconds:Number(document.getElementById("settingHideTagSeconds").value),openSpoolFields:[...document.querySelectorAll(".osField:checked")].reduce((a,x)=>a|Number(x.value),0),diameter:document.getElementById("settingDiameter").value})});if(!response.ok)throw Error();if(webLanguage!==Number(el("languageSelect").value)){
  const updated=await fetch("/api/settings",{cache:"no-store"});
  if(!updated.ok)throw Error();
  acceptLabels(await updated.json());
}
feedback.textContent="Gespeichert.";applyLanguage(webLanguage)}catch{feedback.textContent="Speichern fehlgeschlagen.";applyLanguage(webLanguage)}finally{button.disabled=false}});
// All printer and inventory operations run in the firmware worker.
{
const byId=id=>document.getElementById(id);
let pending=false,smSelected=0,smOffset=0,head=null,chosen=null,stage='',vendor='',material='',page=0,more=false,pickerEpoch=0;
const controls=['saveU1','u1Refresh','u1Assign','u1Send','u1Lookup','u1Browse','u1Prev','u1Next','u1Cancel','saveSm','smHealth','smPrevious','smLoad','smNext','smUse'];
function lock(on){pending=on;controls.forEach(id=>{const el=byId(id);if(el)el.disabled=on});if(!on){byId('u1Prev').disabled=page===0;byId('u1Next').disabled=!more;byId('u1Assign').disabled=!chosen}}
function feedback(id,key,bad=false,code=''){const e=byId(id);e.className='feedback'+(bad?' error':' ok');e.textContent=tw(key)+(code!==''?' ('+code+')':'')}
async function settings(){const r=await fetch('/api/integration/settings',{cache:'no-store'});if(!r.ok)throw Error();const d=await r.json();byId('smUrl').value=d.spoolmanUrl||'';byId('u1Host').value=d.u1Host||'';byId('u1Port').value=d.u1Port||7125}
async function save(where){if(pending)return;lock(true);try{const data={spoolmanUrl:byId('smUrl').value.trim(),u1Host:byId('u1Host').value.trim(),u1Port:Number(byId('u1Port').value)};const r=await fetch('/api/integration/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});if(!r.ok)throw Error();feedback(where,'IntegrationSaved')}catch(e){feedback(where,'IntegrationSettingsError',true)}finally{lock(false)}}
async function job(action,params={},feedbackId='u1JobFeedback'){
 if(pending)return null;lock(true);feedback(feedbackId,'IntegrationWorking');
 try{const response=await fetch('/api/integration/job',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action,...params})});if(!response.ok)throw Error(String(response.status));const started=await response.json();if(!started.ok||!Number.isSafeInteger(started.id)||started.id<1)throw Error();let d;
 do{await new Promise(resolve=>setTimeout(resolve,700));const r=await fetch('/api/integration/job?id='+encodeURIComponent(started.id),{cache:'no-store'});if(!r.ok)throw Error(String(r.status));d=await r.json()}while(d.busy);
 if(d.code===-6)return d;
 if(d.code!==200){feedback(feedbackId,d.code===-10?'IntegrationTouchBusy':d.code===-11?'IntegrationQidiMapping':'IntegrationFailed',true,d.code);return null}
 feedback(feedbackId,action==='sendTag'?'IntegrationSent':'IntegrationSuccess');return d;
 }catch(e){feedback(feedbackId,'IntegrationFailed',true);return null}finally{lock(false)}
}
function rgb(value){const s=String(value||'').replace(/^#/,'');return /^[0-9a-f]{6}([0-9a-f]{2})?$/i.test(s)?'#'+s.slice(0,6):''}
function weight(value){return typeof value==='number'&&Number.isFinite(value)&&value>=0?Math.round(value)+' g':tw('Unspecified')}
function text(tag,cls,value){const e=document.createElement(tag);if(cls)e.className=cls;e.textContent=value||'';return e}
function swatch(value){const e=document.createElement('span');e.className='u1-color';const c=rgb(value);if(c)e.style.backgroundColor=c;return e}
function drawHeads(heads,state){byId('u1PrintState').textContent=state||tw('Unspecified');const parent=byId('u1Heads');parent.replaceChildren();for(let i=0;i<4;i++){const h=(heads||[])[i]||{},button=document.createElement('button'),top=document.createElement('span'),icon=document.createElement('span');button.type='button';button.className='u1-head';top.className='u1-head-top';top.append(text('span','','T'+i));icon.className='u1-nozzle';icon.setAttribute('aria-hidden','true');const c=rgb(h.color);if(c)icon.style.backgroundColor=c;top.append(icon);button.append(top,text('span','u1-material',h.material&&h.material!=='NONE'?h.material:tw('Unspecified')),text('span','u1-muted',h.vendor&&h.vendor!=='NONE'?h.vendor:''));if(h.colorName)button.append(text('span','u1-muted',h.colorName));if(h.spoolId)button.append(text('span','u1-muted','#'+h.spoolId));button.onclick=()=>openPicker(i);parent.append(button)}}
function openPicker(i){pickerEpoch++;head=i;chosen=null;vendor='';material='';stage='';page=0;more=false;byId('u1ChosenHead').textContent='T'+i;byId('u1Picker').hidden=false;byId('u1Overview').hidden=true;byId('u1Selected').hidden=true;byId('u1Pages').hidden=true;byId('u1Choices').replaceChildren();byId('u1Breadcrumb').replaceChildren();byId('u1JobFeedback').textContent='';byId('u1SpoolId').value='';byId('u1Picker').scrollIntoView({block:'start',behavior:'smooth'})}
function closePicker(){pickerEpoch++;head=null;chosen=null;byId('u1Picker').hidden=true;byId('u1Overview').hidden=false;byId('u1JobFeedback').textContent=''}
function drawCrumb(){const e=byId('u1Breadcrumb');e.replaceChildren();if(vendor){const b=document.createElement('button');b.type='button';b.className='quiet';b.textContent=vendor;b.onclick=()=>{vendor='';material='';browse('vendors')};e.append(b)}if(material){e.append(document.createTextNode(' / '));const b=document.createElement('button');b.type='button';b.className='quiet';b.textContent=material;b.onclick=()=>{material='';browse('materials')};e.append(b)}}
function drawChoice(spool){chosen=spool;byId('u1Selected').hidden=false;const body=byId('u1SelectedBody');body.replaceChildren();const line=document.createElement('p');line.append(swatch(spool.color),text('strong','','#'+spool.id+' '+[spool.vendor,spool.material,spool.variant].filter(Boolean).join(' / ')));body.append(line);if(spool.colorName)body.append(text('p','',spool.colorName));const grams=document.createElement('p');grams.append(document.createTextNode(tw('IntegrationRemaining')+': '+weight(spool.remaining)));body.append(grams);byId('u1Assign').disabled=false;byId('u1Selected').scrollIntoView({block:'nearest',behavior:'smooth'})}
async function browse(kind,nextPage=0){if(head===null||pending)return;const epoch=pickerEpoch;stage=kind;page=nextPage;chosen=null;byId('u1Selected').hidden=true;const d=await job(kind,{offset:page*6,vendor,material});if(!d||epoch!==pickerEpoch)return;more=!!d.more;byId('u1Prev').disabled=page===0;byId('u1Next').disabled=!more;byId('u1Pages').hidden=page===0&&!more;drawCrumb();const list=byId('u1Choices');list.replaceChildren();if(kind==='colors'){
 (d.spools||[]).forEach(spool=>{const b=document.createElement('button');b.type='button';b.className='u1-choice';b.append(swatch(spool.color),text('strong','','#'+spool.id+' '+(spool.name||spool.material||'')),text('div','u1-muted',(spool.colorName||'')+(spool.colorName?' / ':'')+weight(spool.remaining)));b.onclick=()=>drawChoice(spool);list.append(b)})
 }else{(d.options||[]).forEach(value=>{const b=document.createElement('button');b.type='button';b.className='u1-choice';b.textContent=value;b.onclick=()=>{if(kind==='vendors'){vendor=value;material='';browse('materials')}else{material=value;browse('colors')}};list.append(b)})}
 if(!list.children.length)feedback('u1JobFeedback','IntegrationNoSpools');}
async function lookup(){chosen=null;byId('u1Selected').hidden=true;byId('u1Assign').disabled=true;const value=byId('u1SpoolId').value.trim(),id=Number(value);if(!/^\d+$/.test(value)||!Number.isSafeInteger(id)||id<1||id>2147483647){feedback('u1JobFeedback','IntegrationNoSelection',true);return}const epoch=pickerEpoch,d=await job('lookup',{spoolId:id});if(!d||epoch!==pickerEpoch)return;const spool=(d.spools||[])[0];if(!spool){feedback('u1JobFeedback','IntegrationNoSpools',true);return}byId('u1Choices').replaceChildren();byId('u1Pages').hidden=true;drawChoice(spool)}
async function assign(){if(!chosen||head===null||pending)return;const id=chosen.id,h=head,epoch=pickerEpoch;if(!window.confirm(tw('IntegrationConfirmAssignment')+'\n\nT'+h+' / #'+id+' / '+[chosen.vendor,chosen.material,chosen.variant,chosen.colorName].filter(Boolean).join(' / ')))return;let d=await job('assign',{spoolId:id,head:h});if(!d||epoch!==pickerEpoch)return;if(d.code===-6){if(!window.confirm(tw('IntegrationConfirm')))return;d=await job('assign',{spoolId:id,head:h,confirmation:d.confirmation});if(!d||epoch!==pickerEpoch||d.code!==200)return}if(d.code===200){closePicker();await refreshHeads()}}
async function refreshHeads(){const d=await job('state',{},'u1StateFeedback');if(d)drawHeads(d.heads,d.printState)}
function drawSpools(spools){const select=byId('smSpool');select.replaceChildren();const initial=document.createElement('option');initial.value='';initial.textContent=tw('IntegrationChooseSpool');select.append(initial);(spools||[]).forEach(spool=>{const option=document.createElement('option');option.value=spool.id;option.textContent='#'+spool.id+' '+[spool.vendor,spool.material,spool.name,spool.color].filter(Boolean).join(' / ');select.append(option)});if(smSelected)select.value=String(smSelected)}
async function smRun(action,params={},feedbackId='smJobFeedback'){const d=await job(action,params,feedbackId);if(d&&action==='spools'){drawSpools(d.spools);if(!(d.spools||[]).length)feedback(feedbackId,'IntegrationNoSpools')}return d}
byId('smSpool').onchange=e=>{smSelected=Number(e.target.value)||0};byId('saveU1').onclick=()=>save('u1ConfigFeedback');byId('saveSm').onclick=()=>save('smConfigFeedback');byId('smHealth').onclick=()=>smRun('health',{},'smConfigFeedback');byId('smLoad').onclick=()=>{smOffset=0;smRun('spools',{offset:smOffset})};byId('smPrevious').onclick=()=>{smOffset=Math.max(0,smOffset-6);smRun('spools',{offset:smOffset})};byId('smNext').onclick=()=>{smOffset+=6;smRun('spools',{offset:smOffset})};byId('smUse').onclick=()=>{if(!smSelected)return feedback('smJobFeedback','IntegrationNoSelection',true);smRun('useSpool',{spoolId:smSelected,format:byId('smFormat').value})};
byId('u1Refresh').onclick=refreshHeads;byId('u1Cancel').onclick=closePicker;byId('u1Lookup').onclick=lookup;byId('u1SpoolId').onkeydown=e=>{if(e.key==='Enter'){e.preventDefault();lookup()}};byId('u1Browse').onclick=()=>{vendor='';material='';browse('vendors')};byId('u1Prev').onclick=()=>{if(page)browse(stage,page-1)};byId('u1Next').onclick=()=>{if(more)browse(stage,page+1)};byId('u1Assign').onclick=assign;
byId('u1Send').onclick=async()=>{if(pending||head===null)return;const h=head;try{const r=await fetch('/api/integration/tag',{cache:'no-store'});if(!r.ok)throw Error(String(r.status));const tag=await r.json();if(!tag.uid||!tag.vendor||!tag.material||!Number.isSafeInteger(tag.revision))throw Error(tw('IntegrationNoTag'));const details=['T'+h,tag.uid,tag.vendor,tag.material,tag.variant||'',tag.color||''].filter(Boolean).join(' / ');if(!window.confirm(tw('IntegrationConfirmTag')+'\n\n'+details))return;let d=await job('sendTag',{head:h,tagRevision:tag.revision});if(d&&d.code===-6&&window.confirm(tw('IntegrationConfirm')))d=await job('sendTag',{head:h,tagRevision:tag.revision,confirmation:d.confirmation});if(d&&d.code===200){closePicker();await refreshHeads()}}catch(e){feedback('u1JobFeedback','IntegrationFailed',true)}};
settings().catch(()=>{});drawHeads([],'');let initialU1=false;const observer=new MutationObserver(()=>{if(!initialU1&&byId('view-u1').classList.contains('active')){initialU1=true;refreshHeads()}});observer.observe(byId('view-u1'),{attributes:true,attributeFilter:['class']});
}
applyLanguage(1);loadSettings();const initial=location.hash.slice(1);if(names[initial])show(initial);status();setInterval(status,15000)})();
</script></body></html>)BOXRFIDHTML";

