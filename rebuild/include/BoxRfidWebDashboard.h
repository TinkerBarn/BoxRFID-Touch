#pragma once

#include <Arduino.h>

// Serve with: server.send_P(200, "text/html; charset=utf-8", BOXRFID_WEB_DASHBOARD);
// Settings labels are read from /api/settings. Catalogs are fetched on demand.
static const char BOXRFID_WEB_DASHBOARD[] PROGMEM = R"BOXRFIDHTML(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#08121c"><title>BoxRFID</title>
<style>
.u1-head-grid,.u1-choice-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}.u1-head{background:#091824;border:1px solid #28485a;border-radius:16px;min-height:145px;padding:15px;text-align:left;color:var(--text);cursor:pointer;display:flex;flex-direction:column;gap:6px}.u1-head:hover,.u1-head:focus-visible{border-color:var(--teal);background:#102b34}.u1-head-top{display:flex;justify-content:space-between;align-items:center;font-size:17px;font-weight:800}.u1-nozzle{position:relative;display:block;width:35px;height:35px;background:#233d4b;border:2px solid #ffffff99;border-radius:11px 11px 8px 8px;box-shadow:inset 0 -7px 0 #0003}.u1-nozzle:after{content:"";position:absolute;left:8px;bottom:-7px;width:15px;height:7px;background:inherit;clip-path:polygon(0 0,100% 0,65% 100%,35% 100%)}.u1-material{font-weight:750;font-size:18px}.u1-muted{color:var(--muted);font-size:13px}.u1-search-id{display:flex;align-items:end;gap:10px;margin-bottom:14px}.u1-send-only{width:100%;min-height:58px}.u1-search-id label{display:grid;gap:6px;flex:1}.u1-search-id input{width:100%;min-width:0;background:#091620;color:var(--text);padding:11px;border:1px solid var(--stroke);border-radius:10px}.u1-breadcrumb{color:var(--teal2);margin:14px 0 9px}.u1-choice{padding:12px;text-align:left;min-width:0;background:#0b1c29;border:1px solid var(--stroke);border-radius:12px;color:var(--text);cursor:pointer}.u1-choice:hover{border-color:var(--teal)}.u1-color{display:inline-block;width:20px;height:20px;border-radius:6px;border:1px solid #ffffff80;vertical-align:middle;margin-right:8px}.u1-selected{margin:16px 0;padding:16px;background:#102e30;border:1px solid #28605e;border-radius:14px}.u1-selected h3{margin:0 0 8px}.u1-selected button{margin-top:12px}.u1-selected p{margin:6px 0}.u1-choice-grid:empty,.u1-breadcrumb:empty{display:none}@media(max-width:560px){.u1-head-grid{gap:8px}.u1-head{min-height:128px;padding:11px}.u1-choice-grid{grid-template-columns:1fr}}

:root{color-scheme:dark;--bg:#08121c;--surface:#101e2c;--surface2:#152836;--stroke:#243b4b;--text:#f0f7fb;--muted:#a6bbc9;--teal:#55e0c8;--teal2:#8bf4dc;--good:#57ddb0;--warn:#ffd27b;--bad:#ff8f91;--radius:18px;font:15px/1.5 Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif}*{box-sizing:border-box}body{margin:0;min-height:100vh;background:var(--bg);color:var(--text)}button,input{font:inherit}button,a{touch-action:manipulation}button:focus-visible,a:focus-visible,input:focus-visible{outline:3px solid var(--teal2);outline-offset:3px}.shell{min-height:100vh;display:grid;grid-template-columns:220px minmax(0,1fr)}aside{border-right:1px solid var(--stroke);background:#0b1722;padding:24px 14px;position:sticky;top:0;height:100dvh;overflow:auto;display:flex;flex-direction:column;gap:26px}.brand{display:flex;align-items:center;gap:11px;padding:0 10px}.brand-mark{width:37px;height:37px;border-radius:12px;background:linear-gradient(145deg,var(--teal),#15998f);display:grid;place-items:center;color:#06201e;font-weight:900;font-size:19px;box-shadow:0 5px 22px #20d6ca26}.brand strong{display:block;letter-spacing:.04em;font-size:17px}.nav{display:grid;gap:6px}.nav button[data-view=settings]{margin-top:16px}.nav button{width:100%;display:flex;align-items:center;gap:12px;text-align:left;background:transparent;color:var(--muted);border:1px solid transparent;border-radius:12px;padding:11px 12px;cursor:pointer;min-height:44px}.nav button:hover{background:#ffffff08;color:var(--text)}.nav button[aria-current=page]{background:#123a3c;border-color:#1a615d;color:var(--teal2)}.nav .ico{width:20px;text-align:center;font-size:17px}main{min-width:0;max-width:1140px;width:100%;padding:0 36px 48px;margin:0 auto}.topbar{min-height:60px;border-bottom:1px solid #20394b99;display:flex;align-items:center;justify-content:flex-end;gap:16px}.health{display:flex;align-items:center;gap:9px;color:var(--muted);font-size:12px}.led{width:8px;height:8px;border-radius:50%;background:#687985;box-shadow:0 0 0 4px #ffffff08}.led.online{background:var(--good);box-shadow:0 0 0 4px #57ddb01c}.led.offline{background:var(--warn)}.content{padding-top:28px}.view{display:none}.view.active{display:block}.page-head{display:flex;justify-content:space-between;align-items:flex-end;gap:20px;margin:0 0 24px}.eyebrow{color:var(--teal);font-size:11px;font-weight:750;letter-spacing:.14em;text-transform:uppercase;margin:0 0 6px}h1{font-size:clamp(25px,3vw,34px);line-height:1.12;letter-spacing:-.035em;margin:0}h2{font-size:16px;letter-spacing:-.01em;margin:0}.lede{color:var(--muted);margin:9px 0 0;max-width:650px}.grid{display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:16px}.card{grid-column:span 6;min-width:0;background:var(--surface);border:1px solid var(--stroke);border-radius:var(--radius);padding:20px;box-shadow:0 5px 15px #0001}.card.wide{grid-column:span 12}.card.third{grid-column:span 4}.card-head{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:12px}.card p{color:var(--muted);margin:5px 0 16px}.glyph{display:grid;place-items:center;width:38px;height:38px;border-radius:12px;background:#20d6ca15;color:var(--teal);font-size:18px}.primary,.secondary,.quiet{min-height:46px;border-radius:12px;padding:10px 16px;border:1px solid transparent;font-weight:700;cursor:pointer}.primary{background:var(--teal);color:#05201f;box-shadow:0 6px 20px #20d6ca1a}.primary:hover{background:var(--teal2)}.secondary{background:#152a39;border-color:#2a485b;color:var(--text)}.secondary:hover,.quiet:hover{border-color:#397083;background:#1a3040}.quiet{background:transparent;border-color:var(--stroke);color:var(--muted)}button:disabled{opacity:.48;cursor:not-allowed;box-shadow:none}.actions{display:flex;gap:10px;flex-wrap:wrap}.badge{display:inline-flex;align-items:center;gap:7px;border-radius:99px;background:#ffffff0b;padding:5px 10px;font-size:12px;color:var(--muted)}.badge::before{content:"";width:7px;height:7px;background:#637784;border-radius:50%}.badge.good{color:#aaf1d5;background:#57ddb012}.badge.good::before{background:var(--good)}.badge.warn{color:#ffe0a2;background:#ffd27b12}.badge.warn::before{background:var(--warn)}.scan-box{border:1px solid #28605e;background:linear-gradient(130deg,#103332,#0d2028);border-radius:16px;padding:18px}.scan-result{display:none;margin-top:16px}.scan-result.show{display:block}.result-title{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:14px}.result-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}.field{min-width:0;padding:12px;background:#08151f;border:1px solid #20394b;border-radius:12px}.field span{display:block;color:var(--muted);font-size:11px;text-transform:uppercase;letter-spacing:.07em;margin-bottom:3px}.field strong{display:block;overflow-wrap:anywhere;font-size:14px}.color-value{display:flex;align-items:center;gap:8px}.swatch{display:inline-block;flex:0 0 30px;width:30px;height:30px;border-radius:7px;border:1px solid #ffffff70;background:#555}.color-caption{display:flex;flex-direction:column;line-height:1.25}.color-caption small{color:var(--muted);font-weight:500}.settings-tabs{display:flex;gap:6px;flex-wrap:wrap;border-bottom:1px solid var(--stroke);margin:0 0 20px;padding-bottom:12px}.settings-tab{flex:0 0 auto;min-height:44px;padding:8px 12px;border:1px solid transparent;border-radius:10px;background:transparent;color:var(--muted);font-weight:700;cursor:pointer}.settings-tab:hover{background:#ffffff09;color:var(--text)}.settings-tab.active{color:var(--teal2);background:#123a3c;border-color:#1a615d}.settings-pane{display:none}.settings-pane.active{display:block}.range-wrap{display:grid;grid-template-columns:52px minmax(110px,270px);align-items:center;gap:12px}.range-wrap output{text-align:right;font-variant-numeric:tabular-nums;color:var(--teal2);font-weight:750}.range-wrap input[type=range]{width:100%;accent-color:var(--teal);cursor:pointer}.os-fields-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px 12px;margin-top:10px}.os-field-row{display:flex;align-items:center;justify-content:space-between;gap:12px;min-width:0;min-height:44px;margin:0;padding:8px 12px;border:1px solid var(--stroke);border-radius:11px;background:#091620;color:var(--text)}.os-field-row strong{min-width:0;overflow-wrap:anywhere}.os-field-row input{flex:0 0 auto;margin:0}@media(max-width:640px){.os-fields-grid{grid-template-columns:1fr}}.notice{border:1px solid #55462d;background:#30281955;color:#f5d69c;border-radius:12px;padding:12px 14px;font-size:13px}.form-row{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:14px 0;border-bottom:1px solid #20394b}.form-row:last-child{border-bottom:0}.form-row small{display:block;color:var(--muted)}.inline-link{color:var(--teal2);text-decoration:none;font-weight:700}.inline-link:hover{text-decoration:underline}.file{max-width:100%;color:var(--muted)}.progress{height:6px;background:#1b3040;border-radius:99px;overflow:hidden;margin-top:13px;display:none}.progress.show{display:block}.progress i{display:block;width:0;height:100%;background:var(--teal);transition:width .12s}.feedback{min-height:24px;color:var(--muted);font-size:13px;margin:10px 0 0}.feedback.error{color:var(--bad)}.feedback.ok{color:var(--good)}.empty{color:var(--muted);padding:18px;border:1px dashed #294557;border-radius:13px}
@media(max-width:850px){.shell{grid-template-columns:1fr}aside{display:contents}main{padding:0 20px 96px}.topbar{min-height:56px}.content{padding-top:24px}.page-head{align-items:flex-start;flex-direction:column}.card.third{grid-column:span 6}}
@media(max-width:560px){main{padding-left:15px;padding-right:15px}.content{padding-top:20px}.grid{gap:11px}.card,.card.third{grid-column:span 12;padding:16px;border-radius:15px}.result-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.page-head{margin-bottom:18px}.page-head .primary{width:100%}.scan-box{padding:14px}.actions>*{flex:1}.result-title{align-items:flex-start;flex-direction:column}}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{scroll-behavior:auto!important;transition:none!important}}


#view-settings [hidden],#u1SearchId[hidden],#u1BrowseRow[hidden],#view-u1[hidden],#view-spoolman[hidden],.nav button[hidden],#overviewU1[hidden],#overviewSpoolman[hidden]{display:none!important}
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
.catalog-edit input,.catalog-edit select{display:block;margin-top:5px;width:100%;min-height:44px}
#view-settings #catalogColor{padding:4px;width:54px;height:46px;cursor:pointer}
#catalogEditor .actions{justify-content:flex-end;margin-top:16px}
@media(max-width:560px){
  #view-settings .form-row{flex-wrap:wrap;gap:8px}
  #view-settings .form-row>span{flex:1 1 140px}
  #view-settings .range-wrap{width:100%}
  .catalog-tools button,.catalog-actions{flex:1 1 100%}
  .catalog-actions button{flex:1;min-height:44px}

}

.topbar strong{display:none}
.health{flex-wrap:wrap;justify-content:flex-end}
.health .led+span{margin-right:8px}
.stat-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:16px;margin:16px 0}
.stat{border-left:2px solid var(--stroke);padding-left:14px;min-width:0}
.stat span{display:block;color:var(--muted);font-size:13px}
.stat strong{display:block;font-size:clamp(16px,2vw,21px);font-variant-numeric:tabular-nums;overflow-wrap:anywhere}
.links{display:flex;flex-wrap:wrap;gap:16px;border-top:1px solid var(--stroke);padding-top:6px}
.links>*{display:flex;align-items:center;min-height:44px;color:var(--teal2);text-decoration:none;font-weight:600;background:none;padding:0;border:0;cursor:pointer}
.links>*::after,.shortcuts button::after{content:"›";margin-left:9px;font-size:21px}
.links>*:hover{text-decoration:underline}
.shortcuts{grid-column:1/-1;display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
.shortcuts button{display:flex;align-items:center;gap:14px;min-width:0;padding:20px;text-align:left;background:var(--surface);border:1px solid var(--stroke);border-radius:16px;color:var(--text);cursor:pointer}
.shortcuts button:hover{border-color:var(--teal)}
.shortcuts button::after{margin-left:auto;color:var(--teal)}
.shortcuts button:first-child{background:linear-gradient(120deg,#103835,#102a2e);border-color:#21675f}
.shortcuts small{color:var(--muted)}
.shortcuts .glyph{flex-shrink:0}
.actions[hidden]{display:none}
.feedback:empty{display:none}
#pane-system .card{background:transparent;border:0;box-shadow:none;padding:0 0 14px;border-bottom:1px solid var(--stroke);border-radius:0}
#pane-system .card:last-child{border:0;padding-bottom:0}
#pane-system input[type=file]{width:100%;margin-top:8px}
#pane-system .actions>*{flex:1 1 auto}
#pane-system .actions{gap:8px}
#pane-integration .actions{margin-top:16px}
#view-settings input[type=checkbox]{cursor:pointer}

@media(max-width:850px){
  .brand{display:none}
  .nav{display:flex;position:fixed;z-index:5;inset:auto 0 0;gap:3px;padding:6px 6px calc(6px + env(safe-area-inset-bottom));background:#0b1722;border-top:1px solid var(--stroke)}
  .nav [data-view=write]{display:none}
  .nav button{flex:1;min-width:0;flex-direction:column;justify-content:center;text-align:center;gap:4px;padding:4px 2px;font-size:11px;overflow-wrap:anywhere;line-height:1.15;min-height:56px}
  .nav button[data-view=settings]{margin-top:0}
  .nav .ico{font-size:20px}
  .topbar{justify-content:space-between}
  .topbar strong{display:block}
  main{padding-bottom:calc(104px + env(safe-area-inset-bottom))}
  .health{font-size:11px;column-gap:6px}
  .shortcuts button{padding:14px;gap:10px}
}
@media(max-width:620px){
  .page-head{flex-direction:row;align-items:center;flex-wrap:wrap;gap:10px}
  .shortcuts{grid-template-columns:1fr;gap:10px}
  .stat-grid{grid-template-columns:1fr;gap:0;margin:6px 0 12px}
  .stat{display:flex;align-items:center;justify-content:space-between;gap:10px;border:0;padding:9px 0}
  .stat strong{font-size:15px;text-align:right}
  .health{display:grid;grid-template-columns:8px 1fr;padding:6px 0}
  .form-row{flex-wrap:wrap;gap:9px}
  .form-row input:not([type=checkbox],[type=range]),.form-row select{max-width:100%;width:100%}
  .form-row>span{flex:1 1 150px}
  .settings-tabs{display:grid;grid-template-columns:repeat(2,minmax(0,1fr))}
  .settings-tab{padding:7px 3px;overflow-wrap:anywhere}
  .nav button[data-view=settings] span:last-child{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}
  .nav button[data-view=settings] .ico{font-size:25px}
}
#shotLayers{gap:6px;margin:12px 0}
#shotLayers:empty{display:none}
#shotLayers button{flex:none;padding:6px 12px;min-height:40px}
#shotLayers [aria-pressed=true]{color:var(--teal2);border-color:var(--teal)}
#shotWorkspace{overflow:auto;max-height:min(65vh,640px);padding:5px;border:1px solid var(--stroke);border-radius:12px;background:#08121c}
#shotBoard{position:relative;--image-width:min(320px,78%)}
.shot{position:absolute;width:var(--image-width);left:calc((100% - var(--image-width))*var(--x));border-radius:9px;overflow:hidden;background:var(--surface2);box-shadow:0 4px 14px #0006}
.shot.selected{outline:2px solid var(--teal)}
.shot img{display:block;width:100%;height:auto;aspect-ratio:4/3}
.shot button{width:100%;height:38px;display:flex;align-items:center;gap:8px;padding:0 10px;border:0;background:transparent;color:var(--text);cursor:grab;touch-action:none;user-select:none;font-size:13px;font-variant-numeric:tabular-nums}
.shot button::before{content:"⠿";color:var(--teal)}
.shot button:active{cursor:grabbing}
.shot button:focus-visible{outline-offset:-3px}
#logOutput{background:var(--bg);border:1px solid var(--stroke);border-radius:12px;padding:12px;max-height:300px;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere;user-select:text}
#logOutput:empty{display:none}
#wifiCard select,#wifiCard input{width:min(100%,360px)}
#wifiCard .actions{margin:12px 0}
#wifiCurrent{overflow-wrap:anywhere;font-variant-numeric:tabular-nums}
@media(max-width:620px){#wifiCard .form-row>*{flex-basis:100%}}
.integration-config{margin-top:20px;padding-top:20px;border-top:1px solid var(--stroke)}
.integration-config .actions{margin-top:14px}
.integration-config input{width:min(360px,100%)}
@media(max-width:560px){.integration-config .form-row>*{flex-basis:100%}}
</style></head><body><div class="shell">
<aside>
  <div class="brand"><span class="brand-mark" aria-hidden="true">B</span><strong>BoxRFID</strong></div>
  <nav class="nav">
    <button data-view="overview" aria-current="page"><span class="ico" aria-hidden="true">⌂</span><span data-key="Overview"></span></button>
    <button data-view="read"><span class="ico" aria-hidden="true">⌕</span><span data-key="TagRead"></span></button>
    <button data-view="write"><span class="ico" aria-hidden="true">✎</span><span data-key="TagWrite"></span></button>
    <button data-view="u1" id="navU1" hidden><span class="ico" aria-hidden="true">▣</span><span data-key="U1Toolheads"></span></button>
    <button data-view="spoolman" id="navSpoolman" hidden><span class="ico" aria-hidden="true">◉</span><span data-key="Spoolman"></span></button>
    <button data-view="settings"><span class="ico" aria-hidden="true">⚙</span><span data-key="Settings"></span></button>
  </nav>
</aside>
<main><header class="topbar"><strong>BoxRFID</strong><div class="health"><span class="led" id="wifiLed"></span><span id="wifiText">WLAN wird geprüft</span><span class="led" id="nfcLed"></span><span id="nfcText">PN532</span></div></header>
<div class="content">
<section class="view active" id="view-overview">
  <div class="page-head"><h1 data-key="Overview"></h1><span class="badge" id="overviewBadge" role="status" data-status="Gerätestatus wird geladen"></span></div>
  <div class="grid">
    <article class="card wide">
      <div class="card-head"><h2 data-key="Connections"></h2><button class="quiet" id="refreshStatus" data-key="IntegrationRefresh"></button></div>
      <div class="stat-grid">
        <div class="stat"><span data-key="Wifi"></span><strong id="statusWifi"></strong></div>
        <div class="stat"><span data-key="IpAddress"></span><strong id="statusIp"></strong></div>
        <div class="stat"><span>PN532</span><strong id="statusNfc"></strong></div>
        <div class="stat"><span data-key="FirmwareVersion"></span><strong id="statusVersion"></strong></div>
      </div>
      <div class="links"><button data-go="system" data-key="SetupWifi"></button><button data-go="system" data-key="System"></button></div>
    </article>
    <div class="shortcuts">
      <button data-go="read"><span class="glyph" aria-hidden="true">⌕</span><strong data-key="TagRead"></strong></button>
      <button data-go="u1" id="overviewU1" hidden><span class="glyph" aria-hidden="true">▣</span><strong data-key="U1Toolheads"></strong></button>
      <button data-go="spoolman" id="overviewSpoolman" hidden><span class="glyph" aria-hidden="true">◉</span><strong data-key="Spoolman"></strong></button>
      <button data-go="write"><span class="glyph" aria-hidden="true">✎</span><strong data-key="TagWrite"></strong><small data-key="InPlan"></small></button>
    </div>
  </div>
</section>
<section class="view" id="view-read"><div class="page-head"><div><h1 data-key="TagRead"></h1><p class="lede">Lege einen Tag an den PN532. Format und Filamentdaten werden erkannt, soweit das Tagformat unterstützt wird.</p></div></div><article class="card wide"><div class="scan-box"><div class="card-head"><div><p class="eyebrow">BEREIT ZUM SCANNEN</p><h2>Tag an den Leser halten</h2></div><span class="glyph" aria-hidden="true">⌕</span></div><p>Der Scan wartet bis zu fünf Sekunden auf einen Tag.</p><button class="primary" id="scanButton">Scan starten</button><p class="feedback" id="scanFeedback" role="status" aria-live="polite"></p></div><div class="scan-result" id="scanResult" aria-live="polite"><div class="result-title"><h2>Erkannte Tagdaten</h2><span class="badge good" id="tagFormat">Erkannt</span></div><div class="result-grid"><div class="field"><span>UID</span><strong id="tagUid">–</strong></div><div class="field"><span>Format</span><strong id="tagType">–</strong></div><div class="field"><span>Hersteller</span><strong id="tagBrand">–</strong></div><div class="field"><span>Material</span><strong id="tagMaterial">–</strong></div><div class="field"><span>Variante</span><strong id="tagSubtype">–</strong></div><div class="field"><span>Farbe</span><strong class="color-value"><i class="swatch" id="tagSwatch"></i><span class="color-caption"><span id="tagColor">–</span><small id="tagColorHex">–</small></span></strong></div></div></div></article></section>

<section class="view" id="view-write"><div class="page-head"><h1 data-key="TagWrite"></h1><button class="quiet" data-go="overview" data-key="Overview"></button></div><article class="card wide"><div class="notice" data-key="WriteFlowPlanned"></div><div class="form-row"><div><strong>Zielformat</strong><small>QIDI · OpenSpool Standard · OpenSpool Extended</small></div><button class="secondary" disabled>In Planung</button></div><div class="form-row"><div><strong>Datenquelle</strong><small>Manuelle Auswahl · gelesener Tag · Spoolman</small></div><button class="secondary" disabled>In Planung</button></div></article></section>

<section class="view" id="view-u1">
<div class="page-head"><h1 data-key="U1Toolheads"></h1><button class="quiet" id="u1Refresh" data-key="IntegrationRefresh"></button></div>

<article class="card wide" id="u1Overview"><div class="card-head"><h2 data-key="U1Toolheads"></h2><span class="badge" id="u1PrintState"></span></div><div class="u1-head-grid" id="u1Heads"></div><p id="u1StateFeedback" class="feedback" role="status" aria-live="polite"></p></article>
<article class="card wide" id="u1Picker" hidden><div class="card-head"><div><p class="eyebrow" id="u1ChosenHead"></p><h2 data-key="IntegrationChooseSpool"></h2></div><button class="quiet" id="u1Cancel" data-key="Cancel"></button></div>
<div class="u1-search-id" id="u1SearchId"><label><span data-key="IntegrationSpoolId"></span><input id="u1SpoolId" type="number" min="1" max="2147483647" inputmode="numeric"></label><button class="secondary" id="u1Lookup" data-key="IntegrationSearchId"></button></div>
<div class="actions" id="u1BrowseRow"><button class="secondary" id="u1Browse" data-key="IntegrationSearchManufacturer"></button></div><div class="u1-breadcrumb" id="u1Breadcrumb"></div><div class="u1-choice-grid" id="u1Choices"></div><div class="actions" id="u1Pages" hidden><button class="quiet" id="u1Prev" data-key="IntegrationPrevious"></button><button class="quiet" id="u1Next" data-key="IntegrationNext"></button></div>
<div class="u1-selected" id="u1Selected" hidden><h3 data-key="IntegrationSpoolDetails"></h3><div id="u1SelectedBody"></div><button class="primary" id="u1Assign" data-key="IntegrationAssign"></button></div>
<div class="actions"><button class="primary" id="u1Send" data-key="IntegrationSendTag"></button></div><p id="u1JobFeedback" class="feedback" role="status" aria-live="polite"></p></article></section>
<section class="view" id="view-spoolman"><div class="page-head"><h1 data-key="Spoolman"></h1></div><div class="grid"><article class="card wide"><h2 data-key="IntegrationSpools"></h2><label class="form-row"><span data-key="IntegrationChooseSpool"></span><select id="smSpool"><option value="" data-key="IntegrationChooseSpool"></option></select></label><div class="actions"><button class="secondary" id="smPrevious" data-key="IntegrationPrevious"></button><button class="primary" id="smLoad" data-key="IntegrationLoadSpools"></button><button class="secondary" id="smNext" data-key="IntegrationNext"></button></div><label class="form-row"><span data-key="TargetFormat"></span><select id="smFormat"><option value="qidi" data-key="QidiTag"></option><option value="basic" data-key="OpenSpoolBasic"></option><option value="standard" data-key="OpenSpoolStandard"></option><option value="extended" data-key="OpenSpoolExtended"></option></select></label><div class="actions"><button class="primary" id="smUse" data-key="IntegrationUseSpool"></button></div><p id="smJobFeedback" class="feedback"></p></article></div></section>

<section class="view" id="view-settings"><div class="page-head"><h1 data-key="Settings"></h1></div><article class="card wide"><div class="settings-tabs" role="tablist" aria-label="Einstellungskategorien"><button class="settings-tab active" role="tab" aria-selected="true" data-settings-tab="general">Allgemein</button><button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="display">Display</button><button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="openspool" data-key="CatalogOpenSpool"></button>
<button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="qidi" data-key="Qidi"></button>
<button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="sd" data-key="SdCard"></button>
<button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="integration" data-key="IntegrationSupport"></button>
<button class="settings-tab" role="tab" aria-selected="false" data-settings-tab="system" data-key="System"></button></div><div class="settings-pane active" data-settings-pane="general"><h2 id="generalHeading">Allgemein</h2><div class="form-row"><div><strong id="languageLabel">Sprache</strong><small id="languageHelp">Gilt für Touchdisplay und Webinterface.</small></div><select id="languageSelect" class="file" style="width:auto;min-width:170px"><option value="1">English</option><option value="0">Deutsch</option><option value="2">Français</option></select></div><label class="form-row"><span><strong id="autoReadLabel">Tag automatisch lesen</strong><small id="autoReadHelp">Tags am Startbildschirm automatisch erkennen.</small></span><input id="settingAutoRead" type="checkbox"></label><label class="form-row"><span><strong id="detailsLabel">Tag-Details anzeigen</strong><small id="detailsHelp">Zusätzliche Informationen nach dem Lesen anbieten.</small></span><input id="settingDetails" type="checkbox"></label><label class="form-row"><span><strong id="rawLabel">Rohdaten anzeigen</strong><small id="rawHelp">JSON-Inhalt des Tags in den Details anzeigen.</small></span><input id="settingRaw" type="checkbox" disabled></label></div><div class="settings-pane" data-settings-pane="display"><h2 id="displaySettingsHeading">Display</h2><label class="form-row setting-range"><span><strong>Helligkeit</strong></span><div class="range-wrap"><output id="brightnessValue">100%</output><input id="settingBrightness" type="range" min="10" max="100" step="1" value="100"></div></label><label class="form-row setting-range"><span><strong>Kontrast</strong></span><div class="range-wrap"><output id="contrastValue">50%</output><input id="settingContrast" type="range" min="10" max="100" step="1" value="50"></div></label><label class="form-row"><span><strong id="dimEnabledLabel">Dimmen aktivieren</strong></span><input id="settingDimEnabled" type="checkbox"></label><label class="form-row"><span><strong>Inaktivität</strong></span><select id="settingDimTimeout" class="file"><option value="0">10 s</option><option value="1">20 s</option><option value="2">30 s</option><option value="3">1 min</option><option value="4">2 min</option><option value="5">5 min</option><option value="6">10 min</option><option value="7">Nie</option></select></label><label class="form-row"><span><strong>Gedimmte Helligkeit</strong></span><select id="settingDimPercent" class="file"><option>5</option><option>10</option><option>15</option><option>20</option><option>25</option><option>30</option><option>40</option><option>50</option><option>60</option><option>70</option><option>80</option><option>90</option></select></label><label class="form-row"><span><strong id="hideTagEnabledLabel">Tag Info ausblenden</strong></span><input id="settingHideTagEnabled" type="checkbox"></label><label class="form-row"><span><strong id="hideTagSecondsLabel">Ausblenden nach</strong></span><select id="settingHideTagSeconds" class="file"><option value="0">Nie</option><option value="2">2 s</option><option value="3">3 s</option><option value="4">4 s</option><option value="5">5 s</option><option value="6">6 s</option><option value="7">7 s</option><option value="8">8 s</option><option value="9">9 s</option><option value="10">10 s</option><option value="11">11 s</option><option value="12">12 s</option><option value="13">13 s</option><option value="14">14 s</option><option value="15">15 s</option><option value="16">16 s</option><option value="17">17 s</option><option value="18">18 s</option><option value="19">19 s</option><option value="20">20 s</option><option value="21">21 s</option><option value="22">22 s</option><option value="23">23 s</option><option value="24">24 s</option><option value="25">25 s</option><option value="26">26 s</option><option value="27">27 s</option><option value="28">28 s</option><option value="29">29 s</option><option value="30">30 s</option></select></label><div class="actions" style="margin-top:16px"><button class="secondary" id="resetDisplay" type="button">Display zurücksetzen</button></div></div><div class="settings-pane" data-settings-pane="openspool"><h2>OpenSpool-Felder</h2><label class="form-row"><span><strong>OpenSpool Durchmesser</strong></span><select id="settingDiameter" class="file"><option value="1.75">1,75 mm</option><option value="2.85">2,85 mm</option></select></label><div class="os-fields-grid"><label class="os-field-row"><strong>Düse</strong><input type="checkbox" class="osField" value="1"></label><label class="os-field-row"><strong>Druckbett</strong><input type="checkbox" class="osField" value="2"></label><label class="os-field-row"><strong>Alpha</strong><input type="checkbox" class="osField" value="4"></label><label class="os-field-row"><strong>Gewicht</strong><input type="checkbox" class="osField" value="8"></label><label class="os-field-row"><strong>Durchmesser</strong><input type="checkbox" class="osField" value="16"></label><label class="os-field-row"><strong>Weitere Farben</strong><input type="checkbox" class="osField" value="32"></label></div></div>
<div class="settings-pane" data-settings-pane="system"><div class="grid">
<article class="card wide" id="wifiCard">
  <div class="card-head"><h2 data-key="Wifi"></h2><button class="quiet" id="wifiRefresh" data-key="CatalogRefresh"></button></div>
  <p id="wifiCurrent"></p>
  <form id="wifiJoin" autocomplete="off">
    <label class="form-row"><span data-key="WifiName"></span><select name="ssid" id="wifiSsid" required></select></label>
    <label class="form-row"><span data-key="Password"></span><input id="wifiPassword" name="password" maxlength="64" type="password" autocomplete="new-password"></label>
    <div class="actions"><button type="button" class="secondary" id="wifiScan" data-key="WifiSearch"></button>
    <button class="primary" id="wifiConnect" disabled data-key="SaveAndConnect"></button></div>
  </form>
  <form id="wifiAccess">
    <label class="form-row"><span data-key="WifiPreferred"></span><select name="bssid" id="wifiBssid"></select></label>
    <div class="actions"><button type="button" class="secondary" id="wifiFindAp" disabled data-key="WifiScanAp"></button>
    <button id="wifiSaveAp" class="primary" disabled data-key="CatalogSave"></button></div>
  </form>
  <p class="feedback" id="wifiFeedback" role="status"></p>
</article>
<article class="card wide"><div class="card-head"><h2 data-key="Firmware"></h2><span class="glyph" aria-hidden="true">↥</span></div><div class="stat"><span data-key="FirmwareVersion"></span><strong id="uploadVersion"></strong></div><p>Lokale .bin-Firmwaredatei installieren. Das Gerät startet danach neu.</p><form id="otaForm"><label for="firmwareFile" data-key="FirmwareFile"></label><input class="file" id="firmwareFile" name="firmware" type="file" accept=".bin,application/octet-stream" required><div class="actions" style="margin-top:14px"><button class="primary" id="otaButton" type="submit" data-key="InstallFirmware"></button></div><div class="progress" id="otaProgress" aria-hidden="true"><i id="otaBar"></i></div><p class="feedback" id="otaFeedback" role="status" aria-live="polite"></p></form></article><article class="card wide"><div class="card-head"><div><p class="eyebrow">FEHLERANALYSE</p><h2 data-key="ShotTitle"></h2></div><span class="glyph" aria-hidden="true">▣</span></div><p data-key="ShotHelp"></p>
<div class="actions">
  <button class="primary" id="screenShotButton" type="button" data-key="ShotCapture"></button>
  <button class="secondary" id="screenShotSave" type="button" disabled data-key="ShotSave"></button>
</div>
<p class="feedback" id="screenShotFeedback" role="status" aria-live="polite"></p>
<div id="shotLayers" class="actions"></div>
<div id="shotWorkspace" hidden><div id="shotBoard"></div></div>
</article>
<article class="card wide" id="logCard">
  <div class="card-head"><h2 data-key="LogTitle"></h2><span id="logState" class="badge" role="status"></span></div>
  <p data-key="LogHelp"></p>
  <div class="actions">
    <button class="primary" id="logToggle" disabled></button>
    <button class="secondary" id="logClear" disabled data-key="LogClear"></button>
  </div>
  <pre id="logOutput"></pre>
</article></div></div>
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
<div class="settings-pane" data-settings-pane="integration"><label class="form-row"><span><strong data-key="EnableU1"></strong><small data-key="EnableU1Help"></small></span><input id="supportU1" disabled type="checkbox"></label><label class="form-row"><span><strong data-key="EnableSpoolman"></strong><small data-key="EnableSpoolmanHelp"></small></span><input id="supportSpoolman" disabled type="checkbox"></label><div class="actions"><button class="primary" id="saveIntegrationSupport" disabled data-key="CatalogSave"></button></div><p class="feedback" id="supportFeedback" role="status"></p>
<section class="integration-config" id="u1Config" hidden>
  <h2><span data-key="U1Toolheads"></span> · <span data-key="IntegrationConnection"></span></h2>
  <label class="form-row"><span data-key="IntegrationU1Host"></span><input id="u1Host" maxlength="63" autocomplete="off"></label><label class="form-row"><span data-key="IntegrationU1Port"></span><input id="u1Port" type="number" min="1" max="65535" value="7125"></label><div class="actions"><button class="primary" id="saveU1" data-key="CatalogSave"></button></div><p id="u1ConfigFeedback" class="feedback" role="status"></p>
</section>
<section class="integration-config" id="smConfig" hidden>
  <h2><span data-key="Spoolman"></span> · <span data-key="IntegrationConnection"></span></h2>
  <label class="form-row"><span data-key="IntegrationSpoolmanUrl"></span><input id="smUrl" type="url" maxlength="127" autocomplete="off"></label><div class="actions"><button class="primary" id="saveSm" data-key="CatalogSave"></button><button class="secondary" id="smHealth" data-key="IntegrationTest"></button></div><p id="smConfigFeedback" class="feedback"></p>
</section>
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
          <label class="id-field"><span id="idLabel"></span><select id="catalogId" required></select></label>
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


</div></main>

<script>
(()=>{'use strict';const names={overview:1,read:1,write:1,u1:1,spoolman:1,settings:1,system:1};let webLanguage=1;const dictionaries=[{},{"Übersicht":"Overview","Tag lesen":"Read tag","Tag schreiben":"Write tag","U1 Toolheads":"U1 toolheads","Einstellungen":"Settings","FILAMENT CONTROL":"FILAMENT CONTROL","Alles im Blick.":"Everything at a glance.","Tags lesen und Filamentdaten verwalten.":"Read and write tags, then send data to the Snapmaker U1.","Gerätestatus":"Device status","Aktualisieren":"Refresh","QIDI und OpenSpool automatisch erkennen und Daten prüfen.":"Automatically detect QIDI and OpenSpool tags and inspect their data.","Scan öffnen":"Open scanner","Schreibablauf folgt":"Writing flow coming later","U1-Anbindung folgt":"U1 connection coming later","Spoolman-Anbindung folgt":"Spoolman connection coming later","WLAN":"Wi-Fi","IP-Adresse":"IP address","NFC-Leser":"NFC reader","TAG VERWALTUNG":"TAG MANAGEMENT","BEREIT ZUM SCANNEN":"READY TO SCAN","Tag an den Leser halten":"Hold a tag near the reader","Der Scan wartet bis zu fünf Sekunden auf einen Tag.":"The scan waits up to five seconds for a tag.","Scan starten":"Start scan","Erkannte Tagdaten":"Recognized tag data","Hersteller":"Manufacturer","Material":"Material","Variante":"Variant","Farbe":"Color","TAG ERSTELLEN":"CREATE TAG","Zielformat":"Target format","Datenquelle":"Data source","DRUCKER":"PRINTER","INVENTAR":"INVENTORY","GERÄT":"DEVICE","WLAN einrichten":"Set up Wi-Fi","WARTUNG":"MAINTENANCE","Firmware":"Firmware","Firmwaredatei":"Firmware file","Datei auswählen":"Choose file","Firmware installieren":"Install firmware","Verbindungen":"Connections","WLAN verbunden":"Wi-Fi connected","WLAN Setup":"Wi-Fi setup","PN532 bereit":"PN532 ready","PN532 nicht gefunden":"PN532 not found","Sprache und Verhalten von BoxRFID festlegen.":"Set BoxRFID language and behavior.","Allgemein":"General","Sprache":"Language","Gilt für Touchdisplay und Webinterface.":"Applies to the touch display and web interface.","Tag automatisch lesen":"Read tags automatically","Tags am Startbildschirm automatisch erkennen.":"Automatically detect tags on the home screen.","Tag-Details anzeigen":"Show tag details","Zusätzliche Informationen nach dem Lesen anbieten.":"Offer additional information after reading.","Rohdaten anzeigen":"Show raw data","JSON-Inhalt des Tags in den Details anzeigen.":"Show the tag JSON in the details.","Einstellungen speichern":"Save settings","Nicht angegeben":"Not specified","Tag wird gesucht. Bitte an den PN532 halten …":"Searching for a tag. Hold it near the PN532 …","Tag erkannt und Daten gelesen.":"Tag recognized and data read.","Scan fehlgeschlagen.":"Scan failed.","Wird geprüft":"Checking","Gerät bereit":"Device ready","PN532 prüfen":"Check PN532","Firmware wird übertragen …":"Uploading firmware …","Firmware übertragen; Gerät startet neu.":"Firmware uploaded; device is restarting.","Firmwareupdate fehlgeschlagen.":"Firmware update failed.","Verbindung beim Firmwareupload verloren.":"Connection lost during firmware upload.","Filament Control":"Filament Control","System":"System","Spoolman":"Spoolman","Lesen":"Read","Schreiben":"Write","NFC":"NFC","SNAPMAKER":"SNAPMAKER","Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.":"The writing flow is not available yet. No tag will be written.","Manuelle Auswahl · gelesener Tag · Spoolman":"Manual selection · read tag · Spoolman","WLAN-Zugangsdaten werden über das Setupportal eingerichtet.":"Set up Wi-Fi credentials in the setup portal.","Upload: ":"Upload: ","Gerät nicht erreichbar":"Device is unreachable","WLAN wird geprüft":"Checking Wi-Fi","Nicht verbunden":"Not connected","Setupmodus":"Setup mode","Bereit":"Ready","Nicht gefunden":"Not found","Gerät bereit":"Device ready","PN532 prüfen":"Check PN532","Gespeichert.":"Saved.","Speichern fehlgeschlagen.":"Could not save settings."},{"Übersicht":"Vue d’ensemble","Tag lesen":"Lire le tag","Tag schreiben":"Écrire le tag","U1 Toolheads":"Têtes U1","Einstellungen":"Paramètres","FILAMENT CONTROL":"GESTION DU FILAMENT","Alles im Blick.":"Tout en un coup d’œil.","Tags lesen und Filamentdaten verwalten.":"Lire et écrire les tags, puis envoyer les données au Snapmaker U1.","Gerätestatus":"État de l’appareil","Aktualisieren":"Actualiser","QIDI und OpenSpool automatisch erkennen und Daten prüfen.":"Détecter automatiquement les tags QIDI et OpenSpool.","Scan öffnen":"Lancer la lecture","Schreibablauf folgt":"Écriture bientôt disponible","U1-Anbindung folgt":"Connexion U1 bientôt disponible","Spoolman-Anbindung folgt":"Connexion Spoolman bientôt disponible","WLAN":"Wi-Fi","IP-Adresse":"Adresse IP","NFC-Leser":"Lecteur NFC","TAG VERWALTUNG":"GESTION DES TAGS","BEREIT ZUM SCANNEN":"PRÊT À LIRE","Tag an den Leser halten":"Approchez le tag du lecteur","Der Scan wartet bis zu fünf Sekunden auf einen Tag.":"La lecture attend un tag pendant cinq secondes au maximum.","Scan starten":"Lancer la lecture","Erkannte Tagdaten":"Données du tag reconnu","Hersteller":"Fabricant","Material":"Matériau","Variante":"Variante","Farbe":"Couleur","TAG ERSTELLEN":"CRÉER UN TAG","Zielformat":"Format cible","Datenquelle":"Source des données","DRUCKER":"IMPRIMANTE","INVENTAR":"INVENTAIRE","GERÄT":"APPAREIL","WLAN einrichten":"Configurer le Wi-Fi","WARTUNG":"MAINTENANCE","Firmware":"Micrologiciel","Firmwaredatei":"Fichier du micrologiciel","Datei auswählen":"Choisir un fichier","Firmware installieren":"Installer le micrologiciel","Verbindungen":"Connexions","WLAN verbunden":"Wi-Fi connecté","WLAN Setup":"Configuration Wi-Fi","PN532 bereit":"PN532 prêt","PN532 nicht gefunden":"PN532 introuvable","Sprache und Verhalten von BoxRFID festlegen.":"Définir la langue et le comportement de BoxRFID.","Allgemein":"Général","Sprache":"Langue","Gilt für Touchdisplay und Webinterface.":"S’applique à l’écran tactile et à l’interface Web.","Tag automatisch lesen":"Lire les tags automatiquement","Tags am Startbildschirm automatisch erkennen.":"Détecter les tags depuis l’écran d’accueil.","Tag-Details anzeigen":"Afficher les détails du tag","Zusätzliche Informationen nach dem Lesen anbieten.":"Afficher plus d’informations après la lecture.","Rohdaten anzeigen":"Afficher les données brutes","JSON-Inhalt des Tags in den Details anzeigen.":"Afficher le JSON du tag dans les détails.","Einstellungen speichern":"Enregistrer les paramètres","Nicht angegeben":"Non renseigné","Tag wird gesucht. Bitte an den PN532 halten …":"Recherche du tag. Approchez-le du PN532 …","Tag erkannt und Daten gelesen.":"Tag reconnu et données lues.","Scan fehlgeschlagen.":"Échec de la lecture.","Wird geprüft":"Vérification","Gerät bereit":"Appareil prêt","PN532 prüfen":"Vérifier le PN532","Firmware wird übertragen …":"Transfert du micrologiciel …","Firmware übertragen; Gerät startet neu.":"Micrologiciel transféré ; redémarrage.","Firmwareupdate fehlgeschlagen.":"Échec de la mise à jour.","Verbindung beim Firmwareupload verloren.":"Connexion perdue pendant le transfert.","Filament Control":"Gestion du filament","System":"Système","Spoolman":"Spoolman","Lesen":"Lire","Schreiben":"Écrire","NFC":"NFC","SNAPMAKER":"SNAPMAKER","Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.":"L’écriture n’est pas encore disponible. Aucun tag ne sera écrit.","Manuelle Auswahl · gelesener Tag · Spoolman":"Sélection manuelle · tag lu · Spoolman","WLAN-Zugangsdaten werden über das Setupportal eingerichtet.":"Configurez le Wi-Fi depuis le portail de configuration.","Upload: ":"Transfert : ","Gerät nicht erreichbar":"Appareil inaccessible","WLAN wird geprüft":"Vérification du Wi-Fi","Nicht verbunden":"Non connecté","Setupmodus":"Configuration","Bereit":"Prêt","Nicht gefunden":"Introuvable","Gerät bereit":"Appareil prêt","PN532 prüfen":"Vérifier le PN532","Gespeichert.":"Enregistré.","Speichern fehlgeschlagen.":"Échec de l’enregistrement."}];Object.assign(dictionaries[1],{"BoxRFID":"BoxRFID","QIDI, OpenSpool Standard und Extended.":"QIDI, OpenSpool Standard and Extended.","Filamentdaten einem Toolhead zuweisen.":"Assign filament data to a toolhead.","Spulen suchen und Tagdaten daraus übernehmen.":"Find spools and use their data for tags.","Lege einen Tag an den PN532. Format und Filamentdaten werden erkannt, soweit das Tagformat unterstützt wird.":"Place a tag on the PN532. Its format and filament data are detected when supported.","Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.":"The writing flow is not available yet. No tag will be written.","Schreibprofile für QIDI und OpenSpool Standard/Extended werden aufgebaut.":"Write profiles for QIDI and OpenSpool Standard/Extended are being prepared.","Die U1-Verbindung und das Senden sind noch nicht verfügbar. Es werden keine Druckerdaten übertragen.":"The U1 connection and sending are not available yet. No printer data is sent.","Wird später verbunden":"Will be connected later","Spoolman-Daten sollen später als Quelle für QIDI- und OpenSpool-Tags dienen.":"Spoolman data will later be available as a source for QIDI and OpenSpool tags.","Spoolman ist noch nicht verbunden. Die Einrichtung und Tagzuordnung sind in Planung.":"Spoolman is not connected yet. Setup and tag assignment are planned.","Serververbindung":"Server connection","Serveradresse und Verbindungstest":"Server address and connection test","Tagdaten übernehmen":"Use tag data","Filament auswählen und Zielformat prüfen":"Select filament and check target format","WLAN-Zugangsdaten werden über das Setupportal eingerichtet.":"Set up Wi-Fi credentials in the setup portal.","Lokale .bin-Firmwaredatei installieren. Das Gerät startet danach neu.":"Install a local .bin firmware file. The device restarts afterward.","NFC":"NFC","SNAPMAKER":"SNAPMAKER","Lesen":"Read","Schreiben":"Write"});Object.assign(dictionaries[2],{"BoxRFID":"BoxRFID · Gestion du filament","QIDI, OpenSpool Standard und Extended.":"QIDI, OpenSpool Standard et Extended.","Filamentdaten einem Toolhead zuweisen.":"Affecter les données du filament à un toolhead.","Spulen suchen und Tagdaten daraus übernehmen.":"Rechercher des bobines et utiliser leurs données pour les tags.","Lege einen Tag an den PN532. Format und Filamentdaten werden erkannt, soweit das Tagformat unterstützt wird.":"Placez un tag sur le PN532. Son format et ses données sont détectés si le format est pris en charge.","Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.":"L’écriture n’est pas encore disponible. Aucun tag ne sera écrit.","Schreibprofile für QIDI und OpenSpool Standard/Extended werden aufgebaut.":"Les profils QIDI et OpenSpool Standard/Extended sont en préparation.","Die U1-Verbindung und das Senden sind noch nicht verfügbar. Es werden keine Druckerdaten übertragen.":"La connexion U1 et l’envoi ne sont pas encore disponibles. Aucune donnée ne sera envoyée.","Wird später verbunden":"Sera connecté ultérieurement","Spoolman-Daten sollen später als Quelle für QIDI- und OpenSpool-Tags dienen.":"Les données Spoolman pourront alimenter les tags QIDI et OpenSpool.","Spoolman ist noch nicht verbunden. Die Einrichtung und Tagzuordnung sind in Planung.":"Spoolman n’est pas encore connecté. Sa configuration et l’affectation des tags sont prévues.","Serververbindung":"Connexion au serveur","Serveradresse und Verbindungstest":"Adresse du serveur et test de connexion","Tagdaten übernehmen":"Utiliser les données du tag","Filament auswählen und Zielformat prüfen":"Choisir un filament et vérifier le format cible","WLAN-Zugangsdaten werden über das Setupportal eingerichtet.":"Configurez le Wi-Fi depuis le portail de configuration.","Lokale .bin-Firmwaredatei installieren. Das Gerät startet danach neu.":"Installer un fichier .bin local. L’appareil redémarre ensuite.","NFC":"NFC","SNAPMAKER":"SNAPMAKER","Lesen":"Lire","Schreiben":"Écrire"});Object.assign(dictionaries[1],{"CYD · 320 × 240":"CYD · 320 × 240","PN532":"PN532","Gerätestatus wird geladen":"Loading device status","Erkannt":"Recognized","UID":"UID","Format":"Format","QIDI · OpenSpool Standard · OpenSpool Extended":"QIDI · OpenSpool Standard · OpenSpool Extended","In Planung":"Planned","Tagdaten an einen Snapmaker U1 Toolhead senden.":"Send tag data to a Snapmaker U1 toolhead.","Toolhead A1":"Toolhead A1","Toolhead A2":"Toolhead A2","Toolhead A3":"Toolhead A3","Toolhead A4":"Toolhead A4","WLAN einrichten, Status prüfen und Firmware aktualisieren.":"Set up Wi-Fi, check status and update firmware.","VERBINDUNG":"CONNECTION","FEHLERANALYSE":"TROUBLESHOOTING","U1":"U1"});Object.assign(dictionaries[2],{"CYD · 320 × 240":"CYD · 320 × 240","PN532":"PN532","Gerätestatus wird geladen":"Chargement de l’état de l’appareil","Erkannt":"Reconnu","UID":"UID","Format":"Format","QIDI · OpenSpool Standard · OpenSpool Extended":"QIDI · OpenSpool Standard · OpenSpool Extended","In Planung":"Prévu","Tagdaten an einen Snapmaker U1 Toolhead senden.":"Envoyer les données au toolhead Snapmaker U1.","Toolhead A1":"Tête A1","Toolhead A2":"Tête A2","Toolhead A3":"Tête A3","Toolhead A4":"Tête A4","WLAN einrichten, Status prüfen und Firmware aktualisieren.":"Configurer le Wi-Fi, vérifier l’état et mettre à jour le micrologiciel.","VERBINDUNG":"CONNEXION","FEHLERANALYSE":"DIAGNOSTIC","U1":"U1"});Object.assign(dictionaries[1],{"Allgemein":"General","Helligkeit":"Brightness","Kontrast":"Contrast","Inaktivität":"Inactivity","Gedimmte Helligkeit":"Dimmed brightness","OpenSpool-Felder":"OpenSpool fields","Düse":"Nozzle","Druckbett":"Bed","Gewicht":"Weight","Durchmesser":"Diameter","Weitere Farben":"Additional colors","Display zurücksetzen":"Reset display","OpenSpool Durchmesser":"OpenSpool diameter"});Object.assign(dictionaries[2],{"Allgemein":"Général","Helligkeit":"Luminosité","Kontrast":"Contraste","Inaktivität":"Inactivité","Gedimmte Helligkeit":"Luminosité réduite","OpenSpool-Felder":"Champs OpenSpool","Düse":"Buse","Druckbett":"Plateau","Gewicht":"Poids","Durchmesser":"Diamètre","Weitere Farben":"Couleurs supplémentaires","Display zurücksetzen":"Réinitialiser l’écran","OpenSpool Durchmesser":"Diamètre OpenSpool"});Object.assign(dictionaries[1],{"Tag":"Tag","Display":"Display","Dimmen aktivieren":"Enable dimming","Tag Info ausblenden":"Hide tag info","Ausblenden nach":"Hide after","Nie":"Never"});Object.assign(dictionaries[2],{"Tag":"Tag","Display":"Écran","Dimmen aktivieren":"Activer la réduction","Tag Info ausblenden":"Masquer les infos du tag","Ausblenden nach":"Masquer après","Nie":"Jamais"});Object.assign(dictionaries[0],{"IntegrationSupport":"Integrationen","EnableU1":"Snapmaker U1 aktivieren","EnableU1Help":"U1-Toolhead- und Verbindungsoptionen anzeigen.","EnableSpoolman":"Spoolman aktivieren","EnableSpoolmanHelp":"Spoolman-Verbindung und Spulenverwaltung anzeigen."});Object.assign(dictionaries[1],{"IntegrationSupport":"Integrations","EnableU1":"Enable Snapmaker U1","EnableU1Help":"Show U1 toolhead and connection options.","EnableSpoolman":"Enable Spoolman","EnableSpoolmanHelp":"Show Spoolman connection and spool management."});Object.assign(dictionaries[2],{"IntegrationSupport":"Intégrations","EnableU1":"Activer Snapmaker U1","EnableU1Help":"Afficher les options de connexion et de têtes U1.","EnableSpoolman":"Activer Spoolman","EnableSpoolmanHelp":"Afficher la connexion Spoolman et la gestion des bobines."});function tw(s){return (dictionaries[webLanguage]||{})[s]||s}const views=[...document.querySelectorAll(".view")],navButtons=[...document.querySelectorAll("[data-view]")];function applyLanguage(code){webLanguage=Number(code);document.documentElement.lang=webLanguage===0?"de":webLanguage===2?"fr":"en";const walker=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);let node;while(node=walker.nextNode()){if(node.parentElement.closest("script,#wifiFeedback,#wifiCurrent,#wifiSsid,#wifiBssid,#shotBoard,#shotLayers,#screenShotFeedback,[data-status],#logOutput,#logState,#logToggle,#catalogPanel,[data-key],#sdSummary,#sdStatus,#cfgStatus,#qidiCatalogInfo"))continue;if(node.__baseText===undefined)node.__baseText=node.nodeValue;const raw=node.__baseText,match=raw.match(/^(\s*)([\s\S]*?)(\s*)$/);if(match)node.nodeValue=match[1]+tw(match[2])+match[3]}localizeCatalog();document.querySelectorAll('[data-status]').forEach(n=>n.textContent=tw(n.dataset.status));}function show(id){
  if(id==='system'){
    id='settings';
    if(el('tab-system').disabled)pendingSystem=true;
    else el('tab-system').click();
  }
  if(!Object.prototype.hasOwnProperty.call(names,id))return;if((id==='u1'&&document.getElementById('view-u1').hidden)||(id==='spoolman'&&document.getElementById('view-spoolman').hidden))id='overview';views.forEach(v=>v.classList.toggle("active",v.id==="view-"+id));navButtons.forEach(b=>{if(b.dataset.view===id)b.setAttribute("aria-current","page");else b.removeAttribute("aria-current")});history.replaceState(null,"","#"+id);window.scrollTo(0,0)}navButtons.forEach(b=>b.addEventListener("click",()=>show(b.dataset.view)));document.querySelectorAll("[data-go]").forEach(b=>b.addEventListener("click",()=>show(b.dataset.go)));const val=x=>x==null||x===""?"Nicht angegeben":String(x);let lastDimTimeout="2",lastHideSeconds="5";function syncSettingControls(){const details=document.getElementById("settingDetails").checked,raw=document.getElementById("settingRaw");raw.disabled=!details;raw.closest("label").style.opacity=details?"1":".42";if(!details)raw.checked=false;const dim=document.getElementById("settingDimEnabled").checked,dimSelect=document.getElementById("settingDimTimeout");document.getElementById("settingDimPercent").disabled=!dim;document.getElementById("settingDimPercent").closest("label").style.opacity=dim?"1":".42";dimSelect.disabled=!dim;dimSelect.closest("label").style.opacity=dim?"1":".42";const hide=document.getElementById("settingHideTagEnabled").checked,seconds=document.getElementById("settingHideTagSeconds");seconds.disabled=!hide;seconds.closest("label").style.opacity=hide?"1":".42"}function loadSettings(){fetch("/api/settings",{cache:"no-store"}).then(r=>r.json()).then(d=>{document.getElementById("languageSelect").value=String(d.language??1);document.getElementById("settingAutoRead").checked=!!d.autoRead;document.getElementById("settingDetails").checked=!!d.tagDetails;document.getElementById("settingRaw").checked=!!d.rawDetails;document.getElementById("settingBrightness").value=String(d.brightness??100);document.getElementById("settingContrast").value=String(d.contrast??50);document.getElementById("brightnessValue").value=String(d.brightness??100)+"%";document.getElementById("contrastValue").value=String(d.contrast??50)+"%";document.getElementById("settingDimEnabled").checked=d.dimEnabled!==false;lastDimTimeout=String(d.dimDuration??(d.dimTimeout===7?2:d.dimTimeout??2));document.getElementById("settingDimTimeout").value=d.dimEnabled===false?"7":lastDimTimeout;document.getElementById("settingDimPercent").value=String(d.dimPercent??10);document.getElementById("settingHideTagEnabled").checked=d.hideTagEnabled!==false;lastHideSeconds=String(d.hideTagDuration??(d.hideTagSeconds===0?5:d.hideTagSeconds??5));document.getElementById("settingHideTagSeconds").value=d.hideTagEnabled===false?"0":lastHideSeconds;document.querySelectorAll(".osField").forEach(x=>x.checked=!!((d.openSpoolFields??7)&Number(x.value)));document.getElementById("settingDiameter").value=d.diameter||"1.75";syncSettingControls();acceptLabels(d)}).catch(()=>{el("settingsFeedback").textContent=tw("Gerät nicht erreichbar")})}function status(){fetch('/api/status',{cache:'no-store'}).then(r=>{if(!r.ok)throw Error('HTTP '+r.status);return r.json()}).then(d=>{const connected=d.wifi==='connected',nfc=Boolean(d.pn532);document.getElementById('wifiLed').className='led '+(connected?'online':'offline');document.getElementById('wifiText').textContent=connected?'WLAN verbunden':'WLAN Setup';document.getElementById('nfcLed').className='led '+(nfc?'online':'offline');document.getElementById('nfcText').textContent=nfc?'PN532 bereit':'PN532 nicht gefunden';[['statusWifi',connected?'Verbunden':'Nicht verbunden'],['statusIp',d.ip||'Nicht verfügbar'],['statusNfc',nfc?'Bereit':'Nicht gefunden']].forEach(([id,t])=>document.getElementById(id).textContent=t);const version=(d.version||'dev')+(d.build?' · '+d.build:'');document.getElementById('statusVersion').textContent=version;document.getElementById('uploadVersion').textContent=version;const badge=document.getElementById('overviewBadge');badge.textContent=connected&&nfc?'Gerät bereit':(!nfc?'PN532 prüfen':'WLAN einrichten');badge.className='badge '+(connected&&nfc?'good':'warn');updateHealth()
}).catch(()=>{
  for(const id of ['statusWifi','statusIp','statusNfc'])el(id).textContent='Nicht angegeben';
  el('wifiLed').className=el('nfcLed').className='led offline';
  el('wifiText').textContent=el('nfcText').textContent='';
  el('overviewBadge').textContent='Gerät nicht erreichbar';
  el('overviewBadge').className='badge warn';
  updateHealth()
})}
function updateHealth(){
  for(const id of ['wifiText','nfcText','statusWifi','statusNfc','statusIp','overviewBadge']){
    const node=el(id);
    node.dataset.status=node.textContent;
    node.textContent=tw(node.dataset.status)
  }
}
document.getElementById('refreshStatus').addEventListener('click',status);document.getElementById('scanButton').addEventListener('click',async e=>{const b=e.currentTarget,fb=document.getElementById('scanFeedback'),result=document.getElementById('scanResult');b.disabled=true;fb.className='feedback';fb.textContent='Tag wird gesucht. Bitte an den PN532 halten …';result.classList.remove('show');try{const r=await fetch('/api/scan',{cache:'no-store'}),d=await r.json();if(!r.ok)throw Error(d.error||'Scan fehlgeschlagen');[['tagUid',d.uid],['tagType',d.type],['tagBrand',d.brand],['tagMaterial',d.material],['tagSubtype',d.subtype]].forEach(([id,v])=>document.getElementById(id).textContent=val(v));const rawHex=d.colorHex==null?'':String(d.colorHex);const hex=/^#?[0-9a-f]{6}$/i.test(rawHex)?(rawHex.startsWith('#')?rawHex:'#'+rawHex):'#555';document.getElementById('tagSwatch').style.backgroundColor=hex;document.getElementById('tagColor').textContent=d.colorName||'–';document.getElementById('tagColorHex').textContent=rawHex?(rawHex.startsWith('#')?rawHex:'#'+rawHex):'–';document.getElementById('tagFormat').textContent=d.type||'Tag erkannt';[['tagBrand',d.brand],['tagMaterial',d.material],['tagSubtype',d.subtype]].forEach(([id,v])=>{const el=document.getElementById(id).closest('.field');el.hidden=v==null||v==='';});document.getElementById('tagType').closest('.field').hidden=false;result.classList.add('show');fb.className='feedback ok';fb.textContent='Tag erkannt und Daten gelesen.';applyLanguage(webLanguage)}catch(err){fb.className='feedback error';fb.textContent=err.message||'Scan fehlgeschlagen.';applyLanguage(webLanguage)}finally{b.disabled=false}});document.getElementById('otaForm').addEventListener('submit',e=>{e.preventDefault();const file=document.getElementById('firmwareFile').files[0],fb=document.getElementById('otaFeedback'),button=document.getElementById('otaButton'),progress=document.getElementById('otaProgress'),bar=document.getElementById('otaBar');if(!file)return;const x=new XMLHttpRequest();button.disabled=true;fb.className='feedback';fb.textContent='Firmware wird übertragen …';progress.classList.add('show');let pending=0,painted=0;bar.style.width="0%";
x.upload.onprogress=ev=>{if(ev.lengthComputable)pending=Math.min(99,Math.round(ev.loaded/ev.total*100))};
const paintTimer=setInterval(()=>{
  if(painted===pending)return;
  painted=pending;bar.style.width=painted+'%';fb.textContent=painted>=99?(['Daten übertragen · Gerät schreibt Firmware …','Data transferred · Device is writing firmware …','Données transférées · Écriture du firmware …'][webLanguage]||'Firmware wird geschrieben …'):tw('Upload: ')+painted+' %';
},333);
x.onloadend=()=>clearInterval(paintTimer);
x.onload=()=>{fb.className='feedback '+(x.status>=200&&x.status<300?'ok':'error');if(x.status>=200&&x.status<300){bar.style.width='100%';}fb.textContent=x.responseText|| (x.status>=200&&x.status<300?'Firmware übertragen; Gerät startet neu.':'Firmwareupdate fehlgeschlagen.');if(x.status<200||x.status>=300)button.disabled=false;else{fb.textContent='Firmware installiert. Gerät startet neu …';setTimeout(()=>location.reload(),1800)}applyLanguage(webLanguage)};x.onerror=()=>{fb.className='feedback error';fb.textContent='Verbindung beim Firmwareupload verloren.';button.disabled=false;applyLanguage(webLanguage)};x.ontimeout=()=>{fb.className='feedback error';fb.textContent='Firmwareupload nach drei Minuten abgebrochen.';button.disabled=false;applyLanguage(webLanguage)};x.timeout=480000;x.open('POST','/update');x.setRequestHeader('Content-Type','application/octet-stream');x.send(file)});
const el=id=>document.getElementById(id);
const network=el('wifiSsid'),accessPoint=el('wifiBssid'),wifiCard=el('wifiCard');
let wifiInfo=null,wifiBusy=false;
function wifiControls(){
  wifiCard.querySelectorAll('button,input,select').forEach(n=>n.disabled=wifiBusy);
  el('wifiConnect').disabled=wifiBusy||!network.value;
  el('wifiFindAp').disabled=el('wifiSaveAp').disabled=accessPoint.disabled=wifiBusy||!wifiInfo?.ssid;
}
function wifiReport(key,bad=false){
  const msg=el('wifiFeedback');
  msg.className='feedback'+(bad?' error':'');
  if(key)msg.dataset.key=key;
  else delete msg.dataset.key;
  msg.textContent=key?tw(key):'';
}
function listPoints(entries){
  accessPoint.replaceChildren(new Option(tw('WifiAuto'),''));
  for(const n of entries)accessPoint.add(new Option(n.bssid+' · '+n.rssi+' dBm',n.bssid));
  const saved=wifiInfo.bssid;
  if(saved&&![...accessPoint.options].some(o=>o.value===saved))accessPoint.add(new Option(saved+' · '+tw('CatalogSaved'),saved));
  accessPoint.value=saved||'';
}
async function loadWifi(action='info'){
  if(wifiBusy)return;
  const payload=action==='join'?new URLSearchParams(new FormData(el('wifiJoin'))):
                action==='bssid'?new URLSearchParams(new FormData(el('wifiAccess'))):null;
  wifiBusy=true;
  wifiControls();
  wifiReport('IntegrationWorking');
  try{
    const path='/api/wifi/';
    if(payload){
      const response=await fetch(path+action,{method:'POST',body:payload});
      if(!response.ok)throw Error();
      if(action==='join')el('wifiPassword').value='';
      else wifiInfo.bssid=accessPoint.value;
      wifiReport(action==='join'?'WifiJoining':'CatalogSaved');
      return;
    }
    const ap=action==='points';
    const route=ap?'scan?ssid='+encodeURIComponent(wifiInfo.ssid):action;
    const r=await fetch(path+route,{cache:'no-store'});
    if(!r.ok)throw Error();
    const d=await r.json();
    if(action==='info'){
      wifiInfo=d;
      el('wifiCurrent').textContent=[d.ssid,d.currentBssid,d.connected?d.rssi+' dBm':''].filter(Boolean).join(' · ');
      network.replaceChildren();
      if(d.ssid)network.add(new Option(d.ssid,d.ssid));
      listPoints(d.currentBssid?[{bssid:d.currentBssid,rssi:d.rssi}]:[]);
    }else if(ap)listPoints(d);
    else{
      network.replaceChildren();
      for(const n of d)network.add(new Option(n.ssid+' · '+n.rssi+' dBm',n.ssid));
      if(!d.length)return wifiReport('WifiEmpty',true);
    }
    wifiReport('');
  }catch{wifiReport('WifiFailed',true)}
  finally{wifiBusy=false;wifiControls()}
}
el('wifiRefresh').onclick=()=>loadWifi();
el('wifiScan').onclick=()=>loadWifi('scan');
el('wifiFindAp').onclick=()=>loadWifi('points');
el('wifiJoin').onsubmit=e=>{e.preventDefault();loadWifi('join')};
el('wifiAccess').onsubmit=e=>{e.preventDefault();loadWifi('bssid')};
const logToggle=el('logToggle'),logClear=el('logClear'),logState=el('logState'),logOutput=el('logOutput');
let logBusy=false,logEnabled=null;
async function refreshLog(action){
  if(logBusy)return;
  logBusy=true;
  try{
    if(action){
      logToggle.disabled=logClear.disabled=true;
      const response=await fetch('/api/log',{method:'POST',body:new URLSearchParams({action})});
      if(!response.ok)throw Error();
    }
    const r=await fetch('/api/log',{cache:'no-store'});
    if(!r.ok)throw Error();
    const d=await r.json();
    logEnabled=d.enabled;
    logState.dataset.key=logEnabled?'LogActive':'LogInactive';
    logState.className='badge '+(logEnabled?'good':'');
    logToggle.dataset.key=logEnabled?'LogDisable':'LogEnable';
    if(logOutput.textContent!==d.text){
      const follow=logOutput.scrollHeight-logOutput.scrollTop-logOutput.clientHeight<10;
      logOutput.textContent=d.text;
      if(follow)logOutput.scrollTop=logOutput.scrollHeight;
    }
  }catch{
    logState.className='badge warn';
    logState.dataset.key='LogUnknown';
    logEnabled=null;
    delete logToggle.dataset.key;
    logToggle.textContent='';
  }finally{
    logState.textContent=tw(logState.dataset.key);
    logToggle.hidden=logToggle.disabled=logClear.disabled=logEnabled===null;
    if(logEnabled!==null)logToggle.textContent=tw(logToggle.dataset.key);
    logBusy=false;
  }
}
logToggle.onclick=()=>refreshLog(logEnabled?'disable':'enable');
logClear.onclick=()=>refreshLog('clear');
setInterval(()=>{if(!document.hidden&&el('logCard').offsetWidth)refreshLog()},2000);
// Each layer owns one PNG blob URL for this page's lifetime. Keep no history on the device.
const capture=el('screenShotButton'),savePng=el('screenShotSave'),
      board=el('shotBoard'),workspace=el('shotWorkspace'),layers=el('shotLayers'),shotMessage=el('screenShotFeedback');
const canvas=document.createElement('canvas');
canvas.width=320;canvas.height=240;
let selectedShot,stackOrder=0;
function selectShot(shot){
  if(selectedShot){
    selectedShot.layer.classList.remove('selected');
    selectedShot.tab.setAttribute('aria-pressed','false');
  }
  selectedShot=shot;
  shot.layer.classList.add('selected');
  shot.tab.setAttribute('aria-pressed','true');
  shot.layer.style.zIndex=++stackOrder;
  savePng.disabled=false;
  shotMessage.className='feedback ok';
  shotMessage.removeAttribute('data-key');
  shotMessage.textContent=shot.title+' · '+Math.ceil(shot.png.size/1024)+' KiB';
}
function addShot(png,width,height){
  const n=layers.childElementCount+1;
  const title='#'+n+' · '+width+' × '+height+' px · 4:3';
  const layer=document.createElement('div'),tab=document.createElement('button'),
        grip=document.createElement('button'),image=new Image();
  const shot={layer,tab,png,title,url:URL.createObjectURL(png),name:'boxrfid-display-'+new Date().toISOString().replace(/[:.]/g,'-')+'.png'};
  layer.className='shot';
  image.src=shot.url;
  image.alt=title;
  image.draggable=false;
  grip.textContent=title;
  tab.className='quiet';
  tab.textContent='#'+n;
  layer.append(grip,image);
  layers.append(tab);
  board.append(layer);
  workspace.hidden=false;
  let left=Math.max(0,1-(n-1)*.14),top=(n-1)*44;
  function move(x,y){
    left=Math.max(0,Math.min(1,x));
    top=Math.max(0,Math.min(board.clientHeight-layer.offsetHeight,y));
    layer.style.setProperty('--x',left);
    layer.style.top=top+'px';
  }
  board.style.height=(top+310)+'px';
  move(left,top);
  function reveal(){
    selectShot(shot);
    workspace.scrollTop=Math.max(0,top+layer.offsetHeight-workspace.clientHeight+6);
  }
  tab.onclick=reveal;
  layer.onpointerdown=e=>{
    if(!e.isPrimary||e.button!==0)return;
    selectShot(shot);
    if(e.pointerType==='touch'&&e.target===image)return;
    const dx=e.clientX,dy=e.clientY,startLeft=left,startTop=top;
    const range=Math.max(1,board.clientWidth-layer.offsetWidth);
    layer.setPointerCapture(e.pointerId);
    layer.onpointermove=p=>{
      if(p.pointerId===e.pointerId)move(startLeft+(p.clientX-dx)/range,startTop+p.clientY-dy);
    };
  };
  layer.onlostpointercapture=()=>layer.onpointermove=null;
  grip.onkeydown=e=>{
    const delta={ArrowLeft:[-.05,0],ArrowRight:[.05,0],ArrowDown:[0,10],ArrowUp:[0,-10]}[e.key];
    if(delta){e.preventDefault();selectShot(shot);move(left+delta[0],top+delta[1])}
  };
  grip.onclick=()=>selectShot(shot);
  reveal();
}
capture.onclick=async()=>{
  capture.disabled=true;
  shotMessage.className='feedback';
  shotMessage.dataset.key='ShotBusy';
  shotMessage.textContent=tw('ShotBusy');
  try{
    const response=await fetch('/api/screenshot.bmp',{cache:'no-store'});
    if(!response.ok)throw Error();
    const bitmap=await createImageBitmap(await response.blob());
    const {width,height}=bitmap;
    try{
      if(width!==canvas.width||height!==canvas.height)throw Error();
      canvas.getContext('2d').drawImage(bitmap,0,0);
    }finally{bitmap.close()}
    const png=await new Promise(resolve=>canvas.toBlob(resolve,'image/png'));
    if(!png)throw Error();
    addShot(png,width,height);
  }catch{
    shotMessage.className='feedback error';
    shotMessage.dataset.key='ShotFailed';
    shotMessage.textContent=tw('ShotFailed');
  }finally{capture.disabled=false}
};
savePng.onclick=()=>{
  if(!selectedShot)return;
  const a=document.createElement('a');
  a.href=selectedShot.url;
  a.download=selectedShot.name;
  document.body.appendChild(a);
  a.click();
  a.remove();
};
document.getElementById("settingDetails").addEventListener("change",syncSettingControls);document.getElementById("settingDimTimeout").addEventListener("change",e=>{if(e.target.value==="7"){lastDimTimeout=String(document.getElementById("settingDimTimeout").dataset.last||lastDimTimeout);document.getElementById("settingDimEnabled").checked=false}else{lastDimTimeout=e.target.value;document.getElementById("settingDimEnabled").checked=true}syncSettingControls()});document.getElementById("settingDimEnabled").addEventListener("change",e=>{const select=document.getElementById("settingDimTimeout");if(e.target.checked&&select.value==="7")select.value=lastDimTimeout||"2";else if(!e.target.checked&&select.value!=="7"){lastDimTimeout=select.value;select.value="7"}syncSettingControls()});document.getElementById("settingHideTagSeconds").addEventListener("change",e=>{if(e.target.value==="0")document.getElementById("settingHideTagEnabled").checked=false;else{lastHideSeconds=e.target.value;document.getElementById("settingHideTagEnabled").checked=true}syncSettingControls()});document.getElementById("settingHideTagEnabled").addEventListener("change",e=>{const select=document.getElementById("settingHideTagSeconds");if(e.target.checked&&select.value==="0")select.value=lastHideSeconds||"5";else if(!e.target.checked&&select.value!=="0"){lastHideSeconds=select.value;select.value="0"}syncSettingControls()});document.getElementById("settingBrightness").addEventListener("input",e=>document.getElementById("brightnessValue").value=e.target.value+"%");document.getElementById("settingContrast").addEventListener("input",e=>document.getElementById("contrastValue").value=e.target.value+"%");document.getElementById("resetDisplay").addEventListener("click",()=>{document.getElementById("settingBrightness").value="100";document.getElementById("settingContrast").value="50";document.getElementById("brightnessValue").value="100%";document.getElementById("contrastValue").value="50%"});
const tabs=[...document.querySelectorAll('[data-settings-tab]')];
const kind=el('catalogKind'), search=el('catalogSearch'), catalog=el('catalogList'),
      editor=el('catalogEditor'), entryName=el('catalogName'), entryId=el('catalogId'),
      color=el('catalogColor'), hex=el('catalogHex'), file=el('cfgFile'), host=el('printerHost');
const formats={openspool:'CatalogOpenSpool'};
let format='', items=[], editing=-1, busy=false, qidiVerifiedAddress='';
let pendingSystem=false;
function acceptLabels(data){
  const lang=Number(data.language??1);
  if(!data.labels||!data.labels.CatalogDefaults||!dictionaries[lang])throw Error();
  Object.assign(dictionaries[lang],data.labels);
  tabs.forEach(tab=>tab.disabled=busy);
  el('saveSettings').disabled=false;
  applyLanguage(lang);
  if(pendingSystem){pendingSystem=false;el('tab-system').click();}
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
function colorOrder(hex){
  const match=String(hex||'').match(/^#?([0-9a-f]{6})$/i);
  if(!match)return {h:360,s:0,v:0};
  const rgb=parseInt(match[1],16),r=((rgb>>16)&255)/255,g=((rgb>>8)&255)/255,b=(rgb&255)/255;
  const max=Math.max(r,g,b),min=Math.min(r,g,b),delta=max-min;
  let h=0;
  if(delta){if(max===r)h=60*((g-b)/delta%6);else if(max===g)h=60*((b-r)/delta+2);else h=60*((r-g)/delta+4);if(h<0)h+=360;}
  return {h:max===0||delta===0?360:h,s:max===0?0:delta/max,v:max};
}
function renderList(){
  const q=search.value.trim().toLowerCase();
  const fragment=document.createDocumentFragment();
  const ordered=items.map((item,index)=>({item,index})).sort((a,b)=>{
    if(kind.value==='colors'){const ac=colorOrder(a.item.hex),bc=colorOrder(b.item.hex);return ac.h-bc.h||bc.v-ac.v||bc.s-ac.s||a.index-b.index;}
    const ai=Number.isInteger(a.item.id)?a.item.id:Number.MAX_SAFE_INTEGER;
    const bi=Number.isInteger(b.item.id)?b.item.id:Number.MAX_SAFE_INTEGER;
    return ai-bi||a.index-b.index;
  });
  ordered.forEach(({item,index})=>{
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
  const hasId=kind.value!=='colors';
  entryId.disabled=!hasId;
  entryId.closest('label').hidden=!hasId;
  entryId.replaceChildren();
  if(hasId){
    const used=new Set(items.map((entry,i)=>i===index?null:entry.id).filter(Number.isInteger));
    const highest=Math.max(-1,...used);
    const last=Math.min(255,highest+1);
    const choices=[];
    for(let id=0;id<=last;id++)if(!used.has(id))choices.push(id);
    if(Number.isInteger(item.id)&&!choices.includes(item.id))choices.push(item.id);
    choices.sort((a,b)=>a-b);
    for(const id of choices)entryId.add(new Option(String(id),String(id)));
    entryId.value=String(Number.isInteger(item.id)?item.id:choices[0]??0);
  }
  el('idLabel').textContent=tw({manufacturers:'ManufacturerId',materials:'MaterialId',variants:'CatalogId'}[kind.value]||'');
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
  if(!entryId.disabled)change.id=Number(entryId.value);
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
    el('saveSettings').parentElement.hidden=el('settingsFeedback').hidden=name==='qidi'||name==='sd'||name==='integration'||name==='system';
    // QIDI lists are sourced only from the printer CFG. Keep the editable
    // catalog UI exclusive to OpenSpool so QIDI data cannot be customized here.
    el('catalogPanel').hidden=name!=='openspool';
    if(name==='system'){refreshLog();loadWifi();return;}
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
const controls=['saveIntegrationSupport','saveU1','u1Refresh','u1Assign','u1Send','u1Lookup','u1Browse','u1Prev','u1Next','u1Cancel','saveSm','smHealth','smPrevious','smLoad','smNext','smUse'];
function lock(on){pending=on;controls.forEach(id=>{const el=byId(id);if(el)el.disabled=on});if(!on){byId('u1Prev').disabled=page===0;byId('u1Next').disabled=!more;byId('u1Assign').disabled=!chosen}}
function feedback(id,key,bad=false,code=''){const e=byId(id);e.className='feedback'+(bad?' error':' ok');e.textContent=tw(key)+(code!==''?' ('+code+')':'')}
function applyIntegrationVisibility(u1,spoolman){byId('navU1').hidden=!u1;byId('navSpoolman').hidden=!spoolman;byId('overviewU1').hidden=!u1;byId('overviewSpoolman').hidden=!spoolman;byId('view-u1').hidden=!u1;byId('view-spoolman').hidden=!spoolman;byId('u1SearchId').hidden=!spoolman;byId('u1BrowseRow').hidden=!spoolman;byId('u1Send').classList.toggle('u1-send-only',!spoolman);if(!u1&&document.getElementById('view-u1').classList.contains('active'))show('overview');if(!spoolman&&document.getElementById('view-spoolman').classList.contains('active'))show('overview')}
function syncConnectionForms(){
  byId('u1Config').hidden=!byId('supportU1').checked;
  byId('smConfig').hidden=!byId('supportSpoolman').checked;
}
byId('supportU1').onchange=byId('supportSpoolman').onchange=syncConnectionForms;
async function settings(){
  const r=await fetch('/api/integration/settings',{cache:'no-store'});
  if(!r.ok)throw Error();
  const d=await r.json();
  byId('smUrl').value=d.spoolmanUrl||'';
  byId('u1Host').value=d.u1Host||'';
  byId('u1Port').value=d.u1Port||7125;
  byId('supportU1').checked=d.u1Enabled!==false;
  byId('supportSpoolman').checked=d.spoolmanEnabled!==false;
  byId('supportU1').disabled=byId('supportSpoolman').disabled=byId('saveIntegrationSupport').disabled=false;
  syncConnectionForms();
  applyIntegrationVisibility(byId('supportU1').checked,byId('supportSpoolman').checked);
}
async function save(where){if(pending)return;lock(true);try{const data={spoolmanUrl:byId('smUrl').value.trim(),u1Host:byId('u1Host').value.trim(),u1Port:Number(byId('u1Port').value),u1Enabled:byId('supportU1').checked,spoolmanEnabled:byId('supportSpoolman').checked};const r=await fetch('/api/integration/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)});if(!r.ok)throw Error();feedback(where,'IntegrationSaved');applyIntegrationVisibility(data.u1Enabled,data.spoolmanEnabled)}catch(e){feedback(where,'IntegrationSettingsError',true)}finally{lock(false)}}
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
byId('saveIntegrationSupport').onclick=()=>save('supportFeedback');byId('smSpool').onchange=e=>{smSelected=Number(e.target.value)||0};byId('saveU1').onclick=()=>save('u1ConfigFeedback');byId('saveSm').onclick=()=>save('smConfigFeedback');byId('smHealth').onclick=()=>smRun('health',{},'smConfigFeedback');byId('smLoad').onclick=()=>{smOffset=0;smRun('spools',{offset:smOffset})};byId('smPrevious').onclick=()=>{smOffset=Math.max(0,smOffset-6);smRun('spools',{offset:smOffset})};byId('smNext').onclick=()=>{smOffset+=6;smRun('spools',{offset:smOffset})};byId('smUse').onclick=()=>{if(!smSelected)return feedback('smJobFeedback','IntegrationNoSelection',true);smRun('useSpool',{spoolId:smSelected,format:byId('smFormat').value})};
byId('u1Refresh').onclick=refreshHeads;byId('u1Cancel').onclick=closePicker;byId('u1Lookup').onclick=lookup;byId('u1SpoolId').onkeydown=e=>{if(e.key==='Enter'){e.preventDefault();lookup()}};byId('u1Browse').onclick=()=>{vendor='';material='';browse('vendors')};byId('u1Prev').onclick=()=>{if(page)browse(stage,page-1)};byId('u1Next').onclick=()=>{if(more)browse(stage,page+1)};byId('u1Assign').onclick=assign;
byId('u1Send').onclick=async()=>{if(pending||head===null)return;const h=head;try{const r=await fetch('/api/integration/tag',{cache:'no-store'});if(!r.ok)throw Error(String(r.status));const tag=await r.json();if(!tag.uid||!tag.vendor||!tag.material||!Number.isSafeInteger(tag.revision))throw Error(tw('IntegrationNoTag'));const details=['T'+h,tag.uid,tag.vendor,tag.material,tag.variant||'',tag.color||''].filter(Boolean).join(' / ');if(!window.confirm(tw('IntegrationConfirmTag')+'\n\n'+details))return;let d=await job('sendTag',{head:h,tagRevision:tag.revision});if(d&&d.code===-6&&window.confirm(tw('IntegrationConfirm')))d=await job('sendTag',{head:h,tagRevision:tag.revision,confirmation:d.confirmation});if(d&&d.code===200){closePicker();await refreshHeads()}}catch(e){feedback('u1JobFeedback','IntegrationFailed',true)}};
settings().catch(()=>feedback('supportFeedback','IntegrationSettingsError',true));drawHeads([],'');let initialU1=false;const observer=new MutationObserver(()=>{if(!initialU1&&byId('view-u1').classList.contains('active')){initialU1=true;refreshHeads()}});observer.observe(byId('view-u1'),{attributes:true,attributeFilter:['class']});
}
applyLanguage(1);loadSettings();const initial=location.hash.slice(1);if(names[initial])show(initial);status();setInterval(()=>{if(!document.hidden)status()},15000)})();
</script></body></html>)BOXRFIDHTML";

