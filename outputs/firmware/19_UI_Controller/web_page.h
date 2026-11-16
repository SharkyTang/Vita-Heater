#pragma once

const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-CN" data-lang="bi" data-theme="light"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="color-scheme" content="light dark"><title>暖气控制 · Heater Controller</title><style>:root{color-scheme:light;--bg:#f4f6fd;--surface:#fff;--surface2:#f4f6ff;--text:#101b34;--muted:#607092;--line:#e6eafd;--blue:#426bff;--blue2:#2d59e8;--bluepale:#eaf0ff;--shadow:0 5px 15px #20397a08,0 1px 3px #233f8305;--bad:#a84431;--badbg:#fff1eb;--footer-height:96px}
*{box-sizing:border-box}html{min-height:100%;background:var(--bg);scroll-behavior:smooth}body{margin:0;color:var(--text);font:15px -apple-system,BlinkMacSystemFont,"SF Pro Text","PingFang SC","Microsoft YaHei",sans-serif;background:var(--bg);line-height:1.45;-webkit-font-smoothing:antialiased}button,input,select{font:inherit}button{color:inherit;cursor:pointer;border:0;background:none;-webkit-tap-highlight-color:transparent}button:disabled{cursor:default;opacity:.42}button:focus-visible,summary:focus-visible,input:focus-visible,select:focus-visible{outline:3px solid #9ab2ff;outline-offset:3px}button,input,select{min-height:44px}button{touch-action:manipulation}[hidden]{display:none!important}.app{max-width:480px;margin:0 auto;min-height:100svh;padding:21px 18px calc(var(--footer-height) + 22px)}.label{display:flex;flex-direction:column;gap:2px;text-align:left;min-width:0}.cn{font-weight:600}.en{font-weight:400;font-size:.78em;color:var(--muted);line-height:1.3}.line-label{display:inline-flex;align-items:baseline;gap:8px;flex-wrap:wrap}.line-label .en{font-size:12px}.icon{width:23px;height:23px;flex:0 0 23px;object-fit:contain}.icon.blue{filter:invert(39%) sepia(88%) saturate(2300%) hue-rotate(216deg) brightness(101%)}.app-header{display:flex;align-items:center;gap:11px;margin-bottom:23px;min-height:44px}.brand{display:flex;align-items:center;gap:10px;min-width:0;flex:1}.brand>.icon{width:38px;height:38px;flex-basis:38px}.brand .cn{font-size:23px;letter-spacing:.2px}.brand .en{font-size:13px}.header-controls{display:flex;gap:9px}.round-button,.language-button{display:flex;align-items:center;justify-content:center;gap:7px;background:var(--surface);border:1px solid var(--line);border-radius:17px;box-shadow:var(--shadow);height:44px;min-width:44px;padding:0 11px}.language-button{font-size:13px;font-weight:600;padding:0 12px}.language-button .icon{width:19px;height:19px;flex-basis:19px}.page-heading{display:flex;gap:10px;align-items:center;margin:1px 0 20px;min-height:40px}.page-heading .label{flex-direction:row;align-items:baseline;gap:9px}.page-heading .cn{font-size:21px}.page-heading .en{font-size:13px}.back{display:flex;align-items:center;justify-content:center;border-radius:50%;background:var(--surface);width:36px;min-height:36px}.card{background:var(--surface);border:1px solid var(--line);border-radius:22px;box-shadow:var(--shadow)}.hero{height:191px;position:relative;overflow:hidden;border-radius:23px;background-color:#d4e0ff;background-image:url('/assets/hero-light.webp');background-size:cover;background-position:center;margin-bottom:14px;padding:19px 19px 15px;border:1px solid #cbd8ff}.hero-heading{display:flex;gap:8px;align-items:center;position:relative;z-index:1}.hero-heading .icon{width:23px;height:23px}.hero-heading .cn{font-size:14px}.hero-heading .en{font-size:12px}.hero-heading .label{display:block}.hero-heading .en{margin-left:6px}.temperature{font-size:67px;line-height:1.08;letter-spacing:-2px;font-weight:700;font-variant-numeric:tabular-nums;margin:15px 0 10px;position:relative;z-index:1;white-space:nowrap}.temperature small{font-size:30px;vertical-align:top;display:inline-block;letter-spacing:-.7px;margin:6px 0 0 5px}.comfort{display:inline-flex;gap:7px;align-items:center;border-radius:13px;padding:7px 10px;background:#ffffff83;color:#315ed8;font-size:14px;position:relative;z-index:1}.comfort .icon{height:18px;width:18px;flex-basis:18px}.comfort .en{color:inherit;font-size:12px;margin-left:3px}.measure{font-size:11px;color:var(--muted);margin:8px 0 0;min-height:16px}.hero .measure{position:absolute;bottom:11px;right:14px;max-width:43%;text-align:right;font-size:10px;color:#465a85}.history-card{padding:16px 15px 10px;margin-bottom:19px;overflow:hidden}.card-heading{display:flex;justify-content:space-between;gap:6px;align-items:center}.card-heading .cn{font-size:16px}.card-heading .en{font-size:11px}.card-heading .label{display:block}.card-heading .en{margin-left:7px}.icon-button{display:flex;justify-content:center;align-items:center;padding:4px;min-width:32px;min-height:32px}.icon-button .icon{height:20px;width:20px;flex-basis:20px}.chart-wrap{position:relative;height:150px;margin-top:7px}canvas{display:block;width:100%;height:100%;touch-action:pan-y}.chart-notice{margin:0;color:var(--muted);font-size:10px;min-height:15px;line-height:1.4}.chart-tooltip{position:absolute;pointer-events:none;top:5px;right:0;color:white;background:var(--blue);padding:5px 8px;border-radius:8px;box-shadow:0 3px 7px #325eee30;font-size:12px;white-space:nowrap}.manual-actions{display:grid;grid-template-columns:1fr 1.05fr;gap:12px;margin:0 0 17px}.manual-button{border-radius:20px;min-height:78px;padding:14px 11px;background:#e7edff;display:flex;align-items:center;justify-content:center;gap:11px;box-shadow:var(--shadow)}.manual-button .icon{height:28px;width:28px;flex-basis:28px}.manual-button .cn{font-size:18px;white-space:nowrap}.manual-button .en{font-size:12px}.manual-button.primary{background:#416cf9;color:white;box-shadow:0 7px 15px #2d5dee20}.manual-button.primary .en{color:#f1f4ff}.manual-button.primary .icon{filter:brightness(0) invert(1)}.manual-button.primary .cn{font-size:16px}.auto-card{padding:0 15px;margin-bottom:17px}.auto-top{display:flex;align-items:center;gap:10px;padding:15px 0 12px}.auto-icon{background:var(--surface2);border-radius:50%;padding:6px;width:39px;height:39px;display:grid;place-items:center}.auto-top .label{flex:1}.auto-top .cn{font-size:16px}.auto-top .en{font-size:12px}.small-info{min-width:25px;min-height:32px;padding:1px;display:flex;align-items:center;justify-content:center}.small-info .icon{height:16px;width:16px;flex-basis:16px}.switch{width:46px;height:27px;min-height:27px;flex:0 0 46px;border-radius:20px;position:relative;background:#c8d0e1;padding:0;transition:background .18s}.switch::after{content:'';position:absolute;width:23px;height:23px;border-radius:50%;top:2px;left:2px;background:white;box-shadow:0 1px 4px #15265733;transition:transform .18s}.switch[aria-checked="true"]{background:#416bfa}.switch[aria-checked="true"]::after{transform:translateX(19px)}.switch[data-pending="true"]{opacity:.55}.auto-summary{display:flex;justify-content:space-between;align-items:center;width:100%;border-top:1px solid var(--line);padding:12px 0;text-align:left;gap:6px;color:var(--muted);font-size:13px;line-height:1.5}.auto-summary .icon{height:18px;width:18px;flex-basis:18px}.connection-row{display:flex;justify-content:space-between;align-items:center;gap:7px;margin:0 8px;font-size:12px;min-height:30px}.online-status{display:flex;align-items:center;gap:7px;flex-wrap:wrap}.online-status .en{font-size:11px}.dot{height:9px;width:9px;border-radius:50%;background:#bcc6d5;display:inline-block;flex:0 0 9px}.dot.online{background:#3fc375}.cloud-pill{padding:5px 10px;display:flex;align-items:center;gap:5px;border-radius:20px;background:var(--surface2);color:var(--muted);font-size:11px;white-space:nowrap}.cloud-pill .icon{height:16px;width:16px;flex-basis:16px}.setting-group{margin-bottom:13px;overflow:hidden}.setting-group .auto-top{padding:13px 15px;background:var(--surface2)}.setting-group .auto-top .cn{font-size:14px}.setting-group .auto-top .en{font-size:10px}.setting-row{display:flex;align-items:center;gap:11px;min-height:62px;width:100%;padding:12px 14px;text-align:left}.setting-row+.setting-row{border-top:1px solid var(--line)}.setting-row>.label{flex:1}.setting-row .cn{font-size:14px}.setting-row .en{font-size:10px}.setting-row .row-value{font-size:13px;color:var(--text);text-align:right;white-space:nowrap;max-width:45%}.setting-row .chevron{width:14px;height:14px;flex-basis:14px}.setting-row .icon{height:21px;width:21px;flex-basis:21px}.setting-row .row-value+.icon{height:15px;width:15px;flex-basis:15px}.setting-group .setting-row{margin:0 14px;padding-left:0;padding-right:0;width:calc(100% - 28px);min-height:57px}.setting-group .setting-row:first-child{border-top:0}.setting-group>summary.setting-row{margin:0;padding:13px 14px;width:100%;list-style:none}.setting-group>summary::-webkit-details-marker{display:none}.setting-group>summary .label{flex:1}.setting-group>summary .icon:last-child{width:15px;height:15px;flex-basis:15px}.setting-group[open]>summary{border-bottom:1px solid var(--line);background:var(--surface2)}.setting-group[open]>summary .icon:last-child{transform:rotate(180deg)}.advanced-warning{display:flex;gap:10px;padding:13px;border-radius:17px;background:#eaeaff;color:#364c8a;font-size:12px;line-height:1.6;margin-bottom:14px}.advanced-warning>.icon{width:19px;height:19px;flex-basis:19px}.advanced-warning .en{font-size:11px;display:block;margin-top:3px}.calibration-body{padding:13px}.field-label{font-size:13px;display:block;margin:0 0 6px}.field-label .en{font-size:10px;margin-left:6px}input,select{width:100%;border:1px solid #9aa9cb;background:var(--surface);color:var(--text);border-radius:10px;padding:9px 11px;outline-offset:2px}input:disabled,select:disabled{background:var(--surface2)}.row{display:flex;gap:7px;margin:9px 0}.row>*{flex:1;min-width:0}.soft-button{min-height:43px;border-radius:11px;background:var(--bluepale);color:var(--blue);padding:7px 8px;font-size:12px;line-height:1.35}.soft-button .en{font-size:10px;color:inherit}.calibration-body .label{text-align:center}.hint{font-size:11px;color:var(--muted);line-height:1.6;margin:7px 0}.bad{color:var(--bad)!important;background:var(--badbg)!important}.help-details{margin:10px 0 0}.help-details>summary{color:var(--muted);font-size:12px;cursor:pointer;min-height:32px;padding:6px 0}.help-details p{font-size:11px;line-height:1.65;color:var(--muted)}.notice-box{padding:10px;border-radius:12px;background:var(--surface2)}.wide{width:100%;margin-top:8px}.diagnostic-body{padding:12px 14px}.field-store{display:none}.mode-chip{display:inline-block;color:var(--blue);background:var(--bluepale);padding:3px 7px;border-radius:7px;font-size:10px;font-weight:500;margin-top:3px}.footer{position:fixed;z-index:20;left:50%;bottom:0;transform:translateX(-50%);width:100%;max-width:480px;background:var(--surface);border-top:1px solid var(--line);box-shadow:0 -6px 22px #20397a04;padding-bottom:env(safe-area-inset-bottom,0px)}.bottom-nav{height:73px;display:grid;grid-template-columns:repeat(3,1fr);gap:8px;padding:7px 20px 5px}.nav-button{display:flex;flex-direction:column;align-items:center;justify-content:center;border-radius:16px;gap:1px;color:var(--muted);padding:0 3px}.nav-button .icon{width:23px;height:23px;flex-basis:23px}.nav-button .label{text-align:center;gap:0}.nav-button .cn{font-size:12px;font-weight:500}.nav-button .en{font-size:10px;color:inherit}.nav-button.active{background:var(--bluepale);color:var(--blue)}.nav-button.active .icon{filter:invert(39%) sepia(88%) saturate(2300%) hue-rotate(216deg)}.action-dock{padding:11px 16px 8px;max-height:220px;overflow:auto;border-bottom:1px solid var(--line)}.action-row{display:flex;align-items:center;gap:9px}.action-row .status{flex:1;font-size:12px;font-weight:600;line-height:1.5}.cancel{background:#fff0f0;border-radius:11px;color:#a74747;min-width:104px;min-height:40px;padding:8px 11px;font-size:12px}.action-dock .hint{margin:6px 0 0;font-size:11px}.dismiss{float:right;min-height:24px;padding:0 3px;font-size:11px;color:var(--muted)}.draft-bar{padding:11px 16px;display:flex;align-items:center;gap:8px;border-bottom:1px solid var(--line);background:var(--bluepale)}.draft-bar .label{flex:1}.draft-bar .cn{font-size:12px}.draft-bar .en{font-size:10px}.draft-bar button{background:var(--blue);color:white;border-radius:10px;padding:9px 12px;font-size:12px;max-width:65%;min-height:40px}.sheet-shade{position:fixed;inset:0;z-index:40;background:#101a3655;display:flex;align-items:flex-end;justify-content:center;padding:18px}.sheet{width:100%;max-width:440px;max-height:85svh;overflow:auto;background:var(--surface);border:1px solid var(--line);border-radius:25px;padding:21px 20px calc(20px + env(safe-area-inset-bottom,0px));box-shadow:0 12px 50px #0d163b44}.sheet-title{display:flex;align-items:center;gap:10px;margin-bottom:18px}.sheet-title .label{flex:1}.sheet-title .cn{font-size:18px}.sheet-title .en{font-size:13px}.sheet-title .icon-button{background:var(--surface2);border-radius:50%}.sheet-actions{display:flex;gap:9px;margin-top:17px}.sheet-actions>*{flex:1;min-width:0;min-height:45px;border-radius:12px;background:var(--bluepale);color:var(--blue);font-weight:600}.sheet-actions .primary{background:var(--blue);color:white}.choice-button{display:flex;align-items:center;width:100%;min-height:56px;padding:12px;border:1px solid var(--line);border-radius:12px;margin-top:8px;text-align:left;gap:8px}.choice-button .label{flex:1}.choice-button.selected{border-color:#98b1ff;background:var(--bluepale)}.sheet-chart .chart-wrap{height:270px}.sheet-help{font-size:13px;color:var(--muted);line-height:1.65}.sheet-help .en{display:block;margin-top:7px;font-size:12px}.editor-value{font-size:23px;text-align:center;min-height:57px}.page-intro{font-size:11px;line-height:1.6;color:var(--muted);padding:0 4px;margin:0 0 14px}html[data-lang="zh"] .en{display:none!important}html[data-lang="en"] .cn{display:none!important}html[data-lang="en"] .en{font-size:inherit;color:inherit;font-weight:inherit;line-height:inherit}html[data-lang="en"] .brand .en{font-size:17px;font-weight:650}html[data-lang="en"] .manual-button .en{font-size:14px;font-weight:600}html[data-lang="en"] .setting-row .en{font-size:13px;font-weight:500}html[data-lang="en"] .hero-heading .en{font-size:13px;margin:0}html[data-lang="en"] .page-heading .en{font-size:21px;font-weight:600}html[data-lang="en"] .nav-button .en{font-size:11px}html[data-theme="dark"]{color-scheme:dark;--bg:#172033;--surface:#242e42;--surface2:#2b354b;--text:#f0f4ff;--muted:#b0bdd7;--line:#38435c;--blue:#90adff;--blue2:#7c9dff;--bluepale:#344461;--shadow:0 5px 16px #050b1920;--bad:#ffd0c0;--badbg:#583c3b}html[data-theme="dark"] .hero{background-color:#344666;background-image:url('/assets/hero-dark.webp');border-color:#4b6189}html[data-theme="dark"] .comfort{background:#f0f5ff23;color:#f0f5ff}html[data-theme="dark"] .hero .measure{color:#c3d1ed}html[data-theme="dark"] .advanced-warning{background:#303b60;color:#d7e1ff}html[data-theme="dark"] .manual-button{background:#34425e}html[data-theme="dark"] .manual-button.primary{background:#496fe4}html[data-theme="dark"] .icon{filter:brightness(0) invert(.8)}html[data-theme="dark"] .icon.blue,html[data-theme="dark"] .nav-button.active .icon{filter:invert(75%) sepia(26%) saturate(1200%) hue-rotate(189deg)}html[data-theme="dark"] .cancel{background:#513e48;color:#ffd2d2}@media(min-width:600px){.app{margin:20px auto 0;padding-top:23px}.footer{bottom:12px;border:1px solid var(--line);border-radius:24px;overflow:hidden}.sheet-shade{align-items:center}}@media(max-width:400px){.app{padding-left:15px;padding-right:15px}.brand{gap:7px}.brand>.icon{width:32px;height:32px;flex-basis:32px}.brand .cn{font-size:20px}.brand .en{font-size:11px}.header-controls{gap:6px}.language-button{padding:0 9px;font-size:12px}.hero{height:174px;padding:16px}.temperature{font-size:61px;margin-top:12px}.hero-heading .en{font-size:10px;margin-left:3px}.manual-button{padding:12px 7px;gap:8px;min-height:74px}.manual-button .cn{font-size:17px}.manual-button.primary .cn{font-size:14px}.manual-button .en{font-size:11px}.manual-button .icon{width:25px;height:25px;flex-basis:25px}.auto-top .cn{font-size:15px}.connection-row{font-size:11px;margin-left:3px;margin-right:3px}.card-heading .cn{font-size:15px}.card-heading .en{font-size:10px}.history-card{padding:14px 12px 9px}.setting-row{gap:9px}.setting-row .cn{font-size:13px}.setting-row .row-value{font-size:12px}.hero .measure{font-size:9px}}

/* Compact live details, matching the reference card proportions. */
.hero .measure{left:19px;right:auto;bottom:7px;max-width:70%;text-align:left;font-size:9px}.chart-wrap{height:128px}.sheet-chart .chart-wrap{height:270px}.chart-notice{font-size:9px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.online-status{flex:1;flex-wrap:nowrap;min-width:0}.online-status b{display:flex;align-items:baseline;gap:5px;white-space:nowrap;font-size:11px}.online-status .en{font-size:9px;font-weight:400}.cloud-pill{font-size:10px;padding:5px 8px}.auto-summary #autoSummary{display:flex;flex-direction:column;gap:3px}.auto-summary .cn{font-size:12px;font-weight:400}.auto-summary .en{font-size:10px}.manual-button.primary{background:#3f73ff}.switch[aria-checked="true"]{background:#3f73ff}.hero .comfort{padding:6px 10px}.hero .temperature{margin-bottom:7px}

.language-button .icon.tiny{width:12px;height:12px;flex-basis:12px}

/* Match the reference 440×832 content viewport without hiding connectivity. */
.hero{height:182px;margin-bottom:12px}.history-card{margin-bottom:17px}.chart-wrap{height:108px}.sheet-chart .chart-wrap{height:270px}.manual-actions{margin-bottom:15px}.auto-card{margin-bottom:14px}.auto-card .auto-top{padding:11px 0 8px}.auto-card .auto-summary{padding:7px 0}.auto-summary .cn{line-height:1.3}@media(max-width:400px){.hero{height:174px}}

.brand>.brand-art{filter:none!important}.hero .temperature{margin-bottom:1px}.hero .measure{bottom:3px;line-height:11px;min-height:11px;color:#40516f;max-width:85%;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
</style></head>
<body><main class="app">
<header class="app-header" id="homeHeader"><div class="brand"><img class="icon brand-art" src="/assets/brand-heater.webp" alt=""><span class="label"><b class="cn">暖气控制</b><span class="en">Heater Controller</span></span></div><div class="header-controls"><button id="languageButton" class="language-button" type="button" aria-label="界面语言 / Language"><img class="icon" src="/assets/icon-world.svg" alt=""><span id="languageShort">中 / EN</span><img class="icon tiny" src="/assets/icon-chevron-down.svg" alt=""></button><button id="themeButton" class="round-button" type="button" aria-label="切换主题 / Switch theme"><img id="themeIcon" class="icon" src="/assets/icon-moon.svg" alt=""></button></div></header>
<section id="homePage" aria-label="首页 Home">
<article class="hero"><div class="hero-heading"><img class="icon blue" src="/assets/icon-temperature.svg" alt=""><span class="label"><b class="cn">当前室温</b><span class="en">Room Temperature</span></span></div><div id="temperature" class="temperature">— ℃</div><div id="comfort" class="comfort"><img class="icon blue" src="/assets/icon-snowflake.svg" alt=""><span id="comfortText"><b class="cn">等待测量</b><span class="en">Awaiting reading</span></span></div><p id="measure" class="measure">等待新测量</p></article>
<article class="card history-card"><div class="card-heading"><span class="label"><b class="cn">过去24小时温度</b><span class="en">Temperature (Last 24h)</span></span><button id="expandChart" class="icon-button" type="button" aria-label="展开温度曲线 / Expand chart"><img class="icon" src="/assets/icon-arrows-maximize.svg" alt=""></button></div><div class="chart-wrap"><canvas id="historyCanvas" aria-label="真实温度历史 / Recorded temperature history" role="img"></canvas><div id="chartTooltip" class="chart-tooltip" hidden></div></div><p id="historyNotice" class="chart-notice" role="status">正在读取已记录的温度…</p></article>
<div class="manual-actions"><button id="press" class="manual-button" type="button" disabled><img class="icon blue" src="/assets/icon-player-play.svg" alt=""><span class="label"><b class="cn">按一下</b><span class="en">Press Once</span></span></button><button id="warmest" class="manual-button primary" type="button" disabled><img class="icon" src="/assets/icon-stack-2.svg" alt=""><span class="label"><b class="cn">一键最暖 · 按4次</b><span class="en">Max Heat (×4)</span></span></button></div>
<article class="card auto-card"><div class="auto-top"><span class="auto-icon"><img class="icon blue" src="/assets/icon-bolt.svg" alt=""></span><span class="label"><b class="cn">自动低温补按</b><span class="en">Auto Reheat (Low Temp)</span></span><button id="autoInfo" class="small-info" type="button" aria-label="补按规则说明 / Reheat information"><img class="icon" src="/assets/icon-info-circle.svg" alt=""></button><button id="autoSwitch" class="switch" role="switch" aria-checked="false" type="button" disabled aria-label="自动低温补按 / Automatic reheat"></button></div><button id="homeRule" class="auto-summary" type="button"><span id="autoSummary">正在读取补按规则…</span><img class="icon" src="/assets/icon-chevron-right.svg" alt=""></button><p id="autoWarning" class="hint bad" hidden></p></article>
<div class="connection-row"><span class="online-status"><i id="deviceDot" class="dot" aria-hidden="true"></i><b id="deviceConnection">连接中</b></span><span class="cloud-pill"><img class="icon" src="/assets/icon-cloud.svg" alt=""><span id="cloud">Blynk：正在检查</span></span></div>
</section>
<section id="settingsPage" hidden aria-label="设置 Settings"><div class="page-heading"><button id="settingsBack" class="back" type="button" aria-label="返回首页 / Back to home"><img class="icon" src="/assets/icon-arrow-left.svg" alt=""></button><span class="label"><b class="cn">设置</b><span class="en">Settings</span></span></div>
<div id="temperatureSettingsPanel" hidden><article class="card setting-group"><div class="auto-top"><img class="icon blue" src="/assets/icon-bolt.svg" alt=""><span class="label"><b class="cn">自动补按（低温保持）</b><span class="en">Auto Reheat (Low Temp)</span></span><button id="settingsAutoSwitch" class="switch" type="button" role="switch" aria-checked="false" disabled aria-label="自动低温补按 / Automatic reheat"></button></div>
<button id="editBoostC" class="setting-row" type="button"><img class="icon" src="/assets/icon-temperature.svg" alt=""><span class="label"><b class="cn">温度阈值</b><span class="en">Threshold</span></span><span id="boostCValue" class="row-value">— ℃</span><img class="icon chevron" src="/assets/icon-chevron-right.svg" alt=""></button>
<button id="editBoostMinutes" class="setting-row" type="button"><img class="icon" src="/assets/icon-clock.svg" alt=""><span class="label"><b class="cn">持续低温时间</b><span class="en">Duration</span></span><span id="boostMinutesValue" class="row-value">—</span><img class="icon chevron" src="/assets/icon-chevron-right.svg" alt=""></button></article>
<article class="card setting-group"><button id="modeButton" class="setting-row" type="button"><img class="icon" src="/assets/icon-stack-2.svg" alt=""><span class="label"><b class="cn">补按策略</b><span class="en">Reheat Strategy</span></span><span id="modeValue" class="row-value">—</span><img class="icon chevron" src="/assets/icon-chevron-right.svg" alt=""></button></article>
<details id="alertPanel" class="card setting-group"><summary class="setting-row"><img class="icon" src="/assets/icon-bell.svg" alt=""><span class="label"><b class="cn">温度提醒</b><span class="en">Temperature Alert</span></span><span id="alertSummary" class="row-value">—</span><img class="icon" src="/assets/icon-chevron-down.svg" alt=""></summary>
<button id="editAlertC" class="setting-row" type="button"><img class="icon" src="/assets/icon-temperature.svg" alt=""><span class="label"><b class="cn">低温提醒阈值</b><span class="en">Alert Threshold</span></span><span id="alertCValue" class="row-value">— ℃</span><img class="icon chevron" src="/assets/icon-chevron-right.svg" alt=""></button>
<button id="editAlertMinutes" class="setting-row" type="button"><img class="icon" src="/assets/icon-clock.svg" alt=""><span class="label"><b class="cn">提醒持续时间</b><span class="en">Alert Duration</span></span><span id="alertMinutesValue" class="row-value">—</span><img class="icon chevron" src="/assets/icon-chevron-right.svg" alt=""></button><p class="hint" style="padding:0 14px 10px"><span class="cn">提醒独立于补按；低温推送每小时最多一次。</span><span class="en">Alerts work independently. Low-temperature notifications are limited to once per hour.</span></p></details>
<details id="runtimeDetails" class="help-details"><summary><span class="cn">运行状态与重启恢复</span><span class="en">Control status & restart</span></summary><p id="tcRuntimeStatus" class="hint notice-box" role="status">等待读取温度设置…</p><p id="tcResumeStatus" class="hint" role="status" hidden></p><p id="tcAvailability" class="hint">正在读取实际补按是否可用…</p></details>
</div>
<article class="card setting-group"><button id="languageSettings" class="setting-row" type="button"><img class="icon" src="/assets/icon-world.svg" alt=""><span class="label"><b class="cn">界面语言</b><span class="en">Language</span></span><span id="languageValue" class="row-value">中文 / English</span><img class="icon chevron" src="/assets/icon-chevron-right.svg" alt=""></button><button id="themeSettings" class="setting-row" type="button"><img class="icon" src="/assets/icon-moon.svg" alt=""><span class="label"><b class="cn">主题模式</b><span class="en">Theme</span></span><span id="themeValue" class="row-value">跟随系统</span><img class="icon chevron" src="/assets/icon-chevron-right.svg" alt=""></button></article>
<details class="help-details"><summary><span class="cn">补按规则与保存说明</span><span class="en">Reheat rules and saving</span></summary><p><span class="cn">数字参数修改后需保存才生效；开关与策略选择会立即保存模式，使用设备已保存的数字参数。已开始的动作仍由“取消并退回”处理。间隔结束后，重新累计完整的连续低温时间，满足条件就再次补按；不需要先回升1℃。重启恢复最后保存的关闭、试运行或实际补按。无可用记录或时间无法确认，先保护10分钟；有有效记录时，按当前成功保存的两批补按间隔计算剩余等待。等待结束后再重新完整低温计时，不续做旧批次。</span><span class="en">Save numeric changes to apply them. Switches and strategy choices save the mode immediately using the device's saved parameters. Cancel & Return ends the current action. Every repeat requires the interval followed by a new complete low-temperature window; a 1°C recovery is not required.</span></p></details>
</section>
<section id="advancedPage" hidden aria-label="高级设置 Advanced"><div class="page-heading"><button id="advancedBack" class="back" type="button" aria-label="返回首页 / Back to home"><img class="icon" src="/assets/icon-arrow-left.svg" alt=""></button><span class="label"><b class="cn">高级设置</b><span class="en">Advanced</span></span></div>
<div class="advanced-warning"><img class="icon blue" src="/assets/icon-info-circle.svg" alt=""><span><span class="cn">高级设置用于舵机校准和底层参数调整。<br>修改不当可能导致无法按压或设备异常，请谨慎操作。</span><span class="en">For servo calibration and low-level settings.<br>Change with caution.</span></span></div>
<details id="calibrationPanel" class="card setting-group" open><summary class="setting-row"><img class="icon" src="/assets/icon-adjustments.svg" alt=""><span class="label"><b class="cn">舵机位置校准</b><span class="en">Servo Position Calibration</span></span><img class="icon" src="/assets/icon-chevron-down.svg" alt=""></summary><div class="calibration-body"><label class="field-label" for="pulse"><span class="cn">位置（1000–2000 μs）</span><span class="en">Position</span></label><input id="pulse" type="number" inputmode="numeric" min="1000" max="2000" step="1" placeholder="请手动输入 / Enter manually" autocomplete="off" disabled>
<div class="row"><button id="minus" class="soft-button" type="button" disabled>−5 μs</button><button id="jog" class="soft-button" type="button" disabled><span class="label"><b class="cn">移动到此值</b><span class="en">Move</span></span></button><button id="plus" class="soft-button" type="button" disabled>＋5 μs</button></div>
<div class="row"><button id="markRelease" class="soft-button" type="button" disabled><span class="label"><b class="cn">记录完全松开位</b><span class="en">Save Open</span></span></button><button id="markPress" class="soft-button" type="button" disabled><span class="label"><b class="cn">记录刚好触发位</b><span class="en">Save Press</span></span></button></div>
<p id="inputHint" class="hint" role="status">尚未输入位置；请先填入你已确定可安全到达的值。</p><p id="position" class="hint">控制信号尚未启动。</p><p id="calibration" class="hint">松开位：未记录；按压位：未记录</p><p id="leaseNotice" class="hint" role="status">校准每次手动调节后最多保持 15 秒；页面不会自动续期。</p><button id="save" class="soft-button wide" type="button" disabled><span class="cn">保存这两个位置</span><span class="en">Save Both Positions</span></button>
<details class="help-details"><summary><span class="cn">校准操作说明</span><span class="en">Calibration guide</span></summary><p><span class="cn">先确认摆臂周围安全，手动输入试探位置，再点移动。输入值只是控制脉宽，不是实测角度；页面不会自动移动或扫动。 1000–2000 μs；原 09 刻度 n 换算为 1000 + 10 × n。每次微调只有 5 μs，肉眼可能不明显，不要连续盲点。先记录完全松开位，再记录刚好触发位。保存前点“取消并退回”，观察返回完成后保存。已有刚记录或保存的松开位时，取消或15秒无操作都会退回；尚未记录任何松开位时，仅停止控制信号，不能保证机械松开。每次微调只有5μs，不要连续盲点；换舵盘或支架后重新校准。</span><span class="en">Check clearance, enter a trial pulse and tap Move. Pulse width is not a measured angle. The page never sweeps or moves on its own. Mark Open before Press; then Cancel & Return, observe release and save both points. Without a recorded open point, cancellation only stops PWM and cannot guarantee mechanical release. Calibration ends after 15 seconds without a manual adjustment. Recalibrate if the horn or mount changes.</span></p></details></div></details>
<details id="basicPanel" class="card setting-group" open><summary class="setting-row"><img class="icon" src="/assets/icon-adjustments.svg" alt=""><span class="label"><b class="cn">基础参数</b><span class="en">Basic Parameters</span></span><img class="icon" src="/assets/icon-chevron-down.svg" alt=""></summary><div class="setting-row"><img class="icon" src="/assets/icon-plug-connected.svg" alt=""><span class="label"><b class="cn">松开位</b><span class="en">Open Position</span></span><span id="releaseValue" class="row-value">— μs</span></div><div class="setting-row"><img class="icon" src="/assets/icon-temperature.svg" alt=""><span class="label"><b class="cn">按压位</b><span class="en">Press Position</span></span><span id="pressValue" class="row-value">— μs</span></div><button id="editPressCount" class="setting-row" type="button"><img class="icon" src="/assets/icon-clock.svg" alt=""><span class="label"><b class="cn">每批补按次数</b><span class="en">Press Times</span></span><span id="pressCountValue" class="row-value">—</span><img class="icon chevron" src="/assets/icon-chevron-right.svg" alt=""></button><button id="editCooldown" class="setting-row" type="button"><img class="icon" src="/assets/icon-clock.svg" alt=""><span class="label"><b class="cn">两批补按最短间隔</b><span class="en">Interval</span></span><span id="cooldownValue" class="row-value">—</span><img class="icon chevron" src="/assets/icon-chevron-right.svg" alt=""></button></details>
<details class="card setting-group"><summary class="setting-row"><img class="icon" src="/assets/icon-info-circle.svg" alt=""><span class="label"><b class="cn">设备与操作说明</b><span class="en">Device & Operation</span></span><img class="icon" src="/assets/icon-chevron-down.svg" alt=""></summary><div class="diagnostic-body"><p id="bootDetails" class="hint">上次启动原因：等待读取。</p><p class="hint"><span class="cn">“流程完成”只表示动作结束，不证明暖气已到最暖档。四次流程一旦开始，关闭网页或断开 Wi-Fi 后仍由本机继续既定4次；“取消并退回”会终止余下次数并退回松开位。取消只结束本批，停止后续补按须关闭并保存。设备只有升档执行器，不是精确双向恒温控制。重启不续做旧批次，也不自动回位。</span><span class="en">Completion describes software motion, not the heater's level. Closing the page does not cancel a started batch. Cancel ends this batch only; save Off to stop future automatic batches. This actuator only requests higher heat. Restarting does not resume a batch or move the servo home.</span></p></div></details>
</section>
<div class="field-store" hidden><input id="tcAlertC" type="number" min="5" max="30" step="0.1" disabled><input id="tcAlertMinutes" type="number" min="1" max="60" step="1" disabled><input id="tcBoostC" type="number" min="5" max="30" step="0.1" disabled><input id="tcBoostMinutes" type="number" min="1" max="60" step="1" disabled><select id="tcPressCount" disabled><option value="1">1</option><option value="2">2</option><option value="3">3</option><option value="4">4</option></select><input id="tcCooldownMinutes" type="number" min="10" max="180" step="1" disabled><select id="tcMode" disabled><option value="off">Off</option><option value="preview">Preview</option><option id="tcModeOn" value="on" hidden disabled>On</option></select></div>
<noscript><p>请启用JavaScript / Please enable JavaScript.</p></noscript></main>
<footer id="appFooter" class="footer"><div id="draftBar" class="draft-bar" hidden><span class="label"><b class="cn">参数尚未保存</b><span class="en">Unsaved changes</span></span><button id="tcSave" type="button" disabled>保存温度设置</button></div><div id="actionDock" class="action-dock" hidden><button id="dismissNotice" class="dismiss" type="button"><span class="cn">收起</span><span class="en">Dismiss</span></button><div class="action-row"><div id="status" class="status" role="status" aria-live="polite">正在连接，只读取状态…</div><button id="cancel" class="cancel" type="button" disabled><span class="cn">取消并退回</span><span class="en">Cancel & Return</span></button></div><p id="notice" class="hint" role="status">未校准时，正式按压不可用。</p><p id="bootNotice" class="hint bad" role="status" hidden></p><p id="tcSettingsNotice" class="hint" role="status">修改不会自动保存。</p></div><nav class="bottom-nav" aria-label="主导航 / Main navigation"><button id="navHome" class="nav-button active" type="button" aria-current="page"><img class="icon" src="/assets/icon-home.svg" alt=""><span class="label"><b class="cn">首页</b><span class="en">Home</span></span></button><button id="navSettings" class="nav-button" type="button"><img class="icon" src="/assets/icon-settings.svg" alt=""><span class="label"><b class="cn">设置</b><span class="en">Settings</span></span></button><button id="navAdvanced" class="nav-button" type="button"><img class="icon" src="/assets/icon-adjustments.svg" alt=""><span class="label"><b class="cn">高级</b><span class="en">Advanced</span></span></button></nav></footer>
<div id="editorShade" class="sheet-shade" hidden><section class="sheet" role="dialog" aria-modal="true" aria-labelledby="editorTitle"><div class="sheet-title"><span id="editorTitle" class="label"></span><button id="editorClose" class="icon-button" type="button" aria-label="关闭 / Close"><img class="icon" src="/assets/icon-x.svg" alt=""></button></div><input id="editorValue" class="editor-value" inputmode="decimal" type="number"><p id="editorHint" class="hint"></p><div class="sheet-actions"><button id="editorCancel" type="button"><span class="cn">取消</span><span class="en">Cancel</span></button><button id="editorDone" class="primary" type="button"><span class="cn">完成</span><span class="en">Done</span></button></div></section></div>
<div id="choiceShade" class="sheet-shade" hidden><section class="sheet" role="dialog" aria-modal="true" aria-labelledby="choiceTitle"><div class="sheet-title"><span id="choiceTitle" class="label"></span><button id="choiceClose" class="icon-button" type="button" aria-label="关闭 / Close"><img class="icon" src="/assets/icon-x.svg" alt=""></button></div><div id="choiceItems"></div></section></div>
<div id="chartShade" class="sheet-shade" hidden><section class="sheet sheet-chart" role="dialog" aria-modal="true" aria-labelledby="expandedChartTitle"><div class="sheet-title"><span id="expandedChartTitle" class="label"><b class="cn">过去24小时温度</b><span class="en">Temperature (Last 24h)</span></span><button id="chartClose" class="icon-button" type="button" aria-label="关闭 / Close"><img class="icon" src="/assets/icon-x.svg" alt=""></button></div><div class="chart-wrap"><canvas id="expandedCanvas" role="img" aria-label="温度历史 / Temperature history"></canvas></div><p id="expandedHistoryNotice" class="chart-notice"></p></section></div>
<div id="helpShade" class="sheet-shade" hidden><section class="sheet" role="dialog" aria-modal="true" aria-labelledby="autoHelpTitle"><div class="sheet-title"><span id="autoHelpTitle" class="label"><b class="cn">自动低温补按</b><span class="en">Automatic Reheat</span></span><button id="helpClose" class="icon-button" type="button" aria-label="关闭 / Close"><img class="icon" src="/assets/icon-x.svg" alt=""></button></div><p class="sheet-help"><span class="cn">温度低于已保存阈值并持续设定时间后，按所选次数。每次尝试后先等最短间隔，再重新完整检测低温；持续偏低也会重复补按。取消只结束本次；要停止后续自动补按，请关闭并保存。开关立即保存模式，数字参数需单独保存。断电后恢复最后保存模式，不续做旧动作。</span><span class="en">A new batch needs a complete low-temperature window below the saved threshold. Each attempt is followed by the minimum interval and a new full observation period. Low temperature can trigger repeated batches. Cancel ends this batch only; save Off to stop future batches. Mode changes save immediately, while numeric drafts need Save. Restart restores the saved mode without resuming an old action.</span></p></section></div>
<script>
'use strict';
const token='{{TOKEN}}',session='{{SESSION}}';
const el=id=>document.getElementById(id);
let snapshot=null,snapshotAt=0,online=false,expired=false,inFlight=false,reading=false,requestCounter=0,actionRevision=0,stickyNotice=false,lastJogAt=null,lastUserOp=null;
let temperatureDirty=false,temperatureNoticeSticky=false;
const temperatureFields=['tcAlertC','tcAlertMinutes','tcBoostC','tcBoostMinutes','tcPressCount','tcCooldownMinutes','tcMode'];
const phases={idle:'待命',preparing:'准备松开位',pressing:'按压',holding:'短暂停留',returning:'返回',settling:'返回稳定中',intermission:'等待下一次',completed:'按压流程完成',cancelled:'已取消 / 校准已结束，请观察松开情况',calibrating:'正在校准',fault:'控制故障，请现场检查'};
function message(text,bad=false,sticky=true){el('notice').textContent=text;el('notice').className='hint'+(bad?' bad':'');if(sticky)stickyNotice=true;}
function validPulse(value){return /^\d{4}$/.test(String(value))&&Number(value)>=1000&&Number(value)<=2000;}
function inputHint(){
  const value=el('pulse').value;
  el('inputHint').textContent=value===''?'尚未输入位置；请先填入你已确定可安全到达的值。':validPulse(value)?'输入有效；点“移动到此值”后才会移动。':'输入无效：请填 1000–2000 之间的整数；原 09 的 0–100 刻度需要先换算。';
  el('inputHint').className='hint'+(value!==''&&!validPulse(value)?' bad':'');
}
function temperatureControl(s=snapshot){
  const c=s&&s.temperature_control;
  if(!c||typeof c!=='object'||typeof c.actuation_available!=='boolean'||!['off','preview','on'].includes(c.mode))return null;
  for(const [key,min,max] of [['alert_c10',50,300],['alert_minutes',1,60],['boost_c10',50,300],['boost_minutes',1,60],['press_count',1,4],['cooldown_minutes',10,180]]){
    if(!Number.isInteger(c[key])||c[key]<min||c[key]>max)return null;
  }
  return c;
}
function temperatureNotice(value,bad=false,sticky=true){el('tcSettingsNotice').textContent=value;el('tcSettingsNotice').className='hint'+(bad?' bad':'');if(sticky)temperatureNoticeSticky=true;}
function temperatureFormValues(c){return {tcAlertC:(c.alert_c10/10).toFixed(1),tcAlertMinutes:String(c.alert_minutes),tcBoostC:(c.boost_c10/10).toFixed(1),tcBoostMinutes:String(c.boost_minutes),tcPressCount:String(c.press_count),tcCooldownMinutes:String(c.cooldown_minutes),tcMode:c.mode};}
function temperatureSavedValues(c,mode){return {alert_c10:c.alert_c10,alert_minutes:c.alert_minutes,boost_c10:c.boost_c10,boost_minutes:c.boost_minutes,press_count:c.press_count,cooldown_minutes:c.cooldown_minutes,mode};}
function temperaturePendingIdle(s=snapshot){
  const c=temperatureControl(s);
  return !!c&&c.auto_pending===true&&s.controller_busy===false&&!s.pwm&&!s.cooling&&!s.fault&&!['calibrating','fault'].includes(s.phase);
}
function temperatureEditable(){
  const c=temperatureControl();
  return online&&!expired&&!inFlight&&!!c&&!snapshot.fault&&snapshot.phase!=='fault'&&!snapshot.busy&&!snapshot.pwm&&!snapshot.cooling&&snapshot.phase!=='calibrating'&&c.auto_pending!==true;
}
function temperatureModeEditable(){return temperatureEditable()||(online&&!expired&&!inFlight&&temperaturePendingIdle());}
function temperatureResume(c){
  return c&&['off','preview','on'].includes(c.saved_mode)&&['restored','legacy_off','invalid_config','storage_error','unsaved'].includes(c.resume_state)&&Number.isInteger(c.resume_wait_seconds)&&c.resume_wait_seconds>=0&&c.resume_wait_seconds<=4294967295&&typeof c.auto_pending==='boolean'?c:null;
}
function temperatureOffWarning(c){
  const r=temperatureResume(c);if(!r||r.mode!=='off'||!['unsaved','storage_error'].includes(r.resume_state))return '';
  const names={off:'关闭',preview:'试运行',on:'实际补按'};
  return r.saved_mode==='off'?'本次补按已关闭，但本次设置未保存成功；重启仍使用上次成功保存的关闭模式和参数。':'本次补按已临时关闭，但关闭模式未保存成功；重启可能恢复上次保存的'+names[r.saved_mode]+'。请等设备空闲后再手动保存关闭并确认成功。';
}
function renderTemperatureResume(c,s){
  const row=el('tcResumeStatus'),hasInfo=['saved_mode','resume_state','resume_wait_seconds','auto_pending'].some(key=>key in c);
  row.hidden=!hasInfo;if(!hasInfo)return;
  const r=temperatureResume(c);let line='',bad=false;
  if(!r){line='启动恢复状态尚未确认，请查看设备状态；不能确认下次启动模式。';bad=true;}
  else{
    const names={off:'关闭',preview:'试运行',on:'实际补按'};
    line='已记住：'+names[r.saved_mode]+'。';
    if(r.resume_state==='legacy_off')line='旧版本只恢复参数，本次补按保持关闭。若希望实际补按，请重新选择并保存一次，之后重启才会恢复。';
    else if(r.resume_state==='invalid_config'){line='上次保存的设置未能确认，请检查当前参数并重新保存；不会续做旧批次。';bad=true;}
    else if(['storage_error','unsaved'].includes(r.resume_state)){line=temperatureOffWarning(r)||('本次设置未能确认保存，当前模式以上方为准；重启可能恢复上次保存的'+names[r.saved_mode]+'，请查看状态后手动保存。');bad=true;}
    else if(r.mode==='off')line+='当前补按关闭；成功保存关闭后，重启保持关闭。';
    else if(r.mode==='preview')line+='试运行已恢复，重新完整低温计时，只记录计划，不驱动舵机。';
    else if(r.mode==='on'&&!r.actuation_available)line+='当前构建未开放实际补按，不能执行。';
    else if(r.auto_pending)line+=s.controller_busy===false&&!s.pwm?'正在确认本轮补按，尚未开始；可取消本次动作，或选择关闭并保存。':'正在处理本轮补按，动作状态以上方为准。';
    else if(r.resume_wait_seconds>0){const wait=r.resume_wait_seconds;line+='恢复等待剩余'+Math.floor(wait/60)+'分'+wait%60+'秒；正在确认时间与补按间隔，结束后仍需重新连续低温'+r.boost_minutes+'分钟。';}
    else line+='恢复等待已结束，仍需重新满足完整连续低温条件，不补做旧批次。';
  }
  row.textContent=line;row.className='hint'+(bad?' bad':'');
}
function temperatureValues(){
  const c=temperatureControl();if(!c)return {error:'设备尚未提供可用的温度设置。'};
  if(temperaturePendingIdle())return el('tcMode').value==='off'?{values:temperatureSavedValues(c,'off'),off_only:true}:{error:'正在准备补按，当前只能选择关闭并保存；其它参数请等设备空闲后再保存。'};
  const values={};
  for(const [id,key,label] of [['tcAlertC','alert_c10','提醒阈值'],['tcBoostC','boost_c10','补按阈值']]){
    const raw=String(el(id).value).trim(),n=Number(raw);
    if(!/^\d+(?:\.\d)?$/.test(raw)||!Number.isFinite(n)||n<5||n>30)return {error:label+'请输入5–30℃，最多1位小数。'};
    values[key]=Math.round(n*10);
  }
  for(const [id,key,min,max,label] of [['tcAlertMinutes','alert_minutes',1,60,'提醒持续时间'],['tcBoostMinutes','boost_minutes',1,60,'补按持续时间'],['tcPressCount','press_count',1,4,'计划次数'],['tcCooldownMinutes','cooldown_minutes',10,180,'最短间隔']]){
    const raw=String(el(id).value).trim(),n=Number(raw);
    if(!/^\d+$/.test(raw)||!Number.isInteger(n)||n<min||n>max)return {error:label+'请输入'+min+'–'+max+'之间的整数。'};
    values[key]=n;
  }
  values.mode=String(el('tcMode').value);
  if(!['off','preview','on'].includes(values.mode))return {error:'请选择关闭、试运行或实际补按模式。'};
  if(values.mode==='on'&&!c.actuation_available)return {error:'当前构建不允许实际补按，请选择关闭或试运行。'};
  return {values};
}
function renderTemperatureSettings(s){
  const c=temperatureControl(s);el('temperatureSettingsPanel').hidden=!c;
  if(!c){el('tcResumeStatus').hidden=true;return;}
  el('tcModeOn').hidden=!c.actuation_available;el('tcModeOn').disabled=!c.actuation_available;
  el('tcAvailability').textContent=c.actuation_available?(c.mode==='on'?'实际补按已启用；修改参数或关闭模式后也需手动保存。':'选择实际补按后，点击“保存并启用实际补按”才会启用。'):'当前构建未开放实际补按，仅可选择关闭或试运行。';
  if(!temperatureDirty){
    for(const [id,value] of Object.entries(temperatureFormValues(c)))el(id).value=value;
  }
  const modes={off:'关闭（不补按）',preview:'试运行（不驱动舵机）',on:'实际补按（会按键）'};
  let status='当前模式：'+(c.mode==='on'&&!c.actuation_available?'实际补按（当前构建不可用）':modes[c.mode]);
  if(c.mode==='on'&&c.actuation_available)status+=' · 每批'+c.press_count+'次 · 间隔结束后重新检测低温';
  if(typeof c.status==='string'&&c.status)status+=' · '+c.status;
  if(c.mode==='preview'&&Number.isInteger(c.preview_count)&&c.preview_count>=0)status+=' · 试运行计划计数 '+c.preview_count;
  if(c.watching_low){const seconds=Number.isFinite(c.low_elapsed_seconds)?Math.max(0,Math.floor(c.low_elapsed_seconds)):0;status+=' · 低温已持续'+Math.floor(seconds/60)+'分'+seconds%60+'秒';}
  if(c.fired_episode)status+=' · 上一轮已处理，间隔结束后重新累计低温时间';
  if(s.fault||s.phase==='fault')status+=' · 控制故障，实际补按不能执行；请检查设备';
  el('tcRuntimeStatus').textContent=status;el('tcRuntimeStatus').className='status'+(s.fault||s.phase==='fault'?' bad':'');
  renderTemperatureResume(c,s);
  if(!temperatureNoticeSticky)temperatureNotice('设置来自设备；修改后需点击保存，不会自动保存。',false,false);
}
function editTemperatureSettings(event){
  if(!temperatureModeEditable()||(!temperatureEditable()&&event&&event.target&&event.target.id!=='tcMode'))return;
  temperatureDirty=true;
  const checked=temperatureValues(),c=temperatureControl();let draft='已修改，尚未保存。';
  if(!checked.error){
    if(checked.off_only)draft='准备期间可先关闭补按；本次沿用设备当前参数，其余数字草稿保留待稍后保存。';
    else if(checked.values.mode==='on')draft=c.mode==='on'?'已修改，尚未保存；当前仍按已保存的实际补按参数运行。':'已选择实际补按，尚未启用；点击“保存并启用实际补按”后才生效，并在以后重启恢复。';
    else if(c.mode==='on')draft=checked.values.mode==='off'?'已选择关闭，尚未保存；当前实际补按仍在启用，保存后才关闭。':'已选择试运行，尚未保存；当前实际补按仍在启用，保存后只记录计划。';
    else draft=checked.values.mode==='preview'?'已修改，尚未保存；试运行只记录计划，不驱动舵机。':'已修改，尚未保存；关闭模式不补按，低温提醒独立工作。';
  }
  temperatureNotice(checked.error||draft,!!checked.error);
  controls();
}
function available(op){
  if(!online||expired||inFlight||!snapshot)return false;
  if(op==='cancel')return !!snapshot.pwm||(typeof snapshot.controller_busy==='boolean'?snapshot.controller_busy:!!snapshot.busy)||(temperatureControl()||{}).auto_pending===true;
  if(snapshot.fault)return false;
  if(op==='temperature_settings')return temperatureEditable()||(temperatureModeEditable()&&temperaturePendingIdle()&&el('tcMode').value==='off');
  if(op==='press'||op==='warmest')return !!snapshot.calibrated&&!snapshot.busy&&!snapshot.pwm&&!snapshot.cooling&&!(temperatureControl()||{}).auto_pending;
  const calibrating=snapshot.phase==='calibrating';
  if(op==='jog')return !snapshot.cooling&&(!snapshot.busy||calibrating)&&!(temperatureControl()||{}).auto_pending;
  if(op==='mark_release')return calibrating&&!!snapshot.recordable;
  if(op==='mark_press')return calibrating&&!!snapshot.recordable&&!!snapshot.releaseMarked;
  if(op==='save')return !!snapshot.canSave&&!snapshot.busy&&!snapshot.pwm&&validPulse(snapshot.release)&&validPulse(snapshot.press)&&snapshot.release!==snapshot.press;
  return false;
}
function controls(){
  el('press').disabled=!available('press');el('warmest').disabled=!available('warmest');el('cancel').disabled=!available('cancel');
  el('pulse').disabled=!available('jog');
  for(const id of ['jog','minus','plus'])el(id).disabled=!available('jog')||!validPulse(el('pulse').value);
  el('markRelease').disabled=!available('mark_release');el('markPress').disabled=!available('mark_press');el('save').disabled=!available('save');
  inputHint();
  const settingsEnabled=available('temperature_settings');
  for(const id of temperatureFields)el(id).disabled=id==='tcMode'?!temperatureModeEditable():!temperatureEditable();
  el('tcSave').disabled=!settingsEnabled||!!temperatureValues().error;
  const c=temperatureControl();el('temperatureSettingsPanel').hidden=!c;
  el('tcModeOn').disabled=!c||!c.actuation_available;el('tcModeOn').hidden=!c||!c.actuation_available;
  el('tcSave').textContent=c&&c.actuation_available&&el('tcMode').value==='on'?'保存并启用实际补按':'保存温度设置';
}
function renderBoot(s){
  const known=Number.isInteger(s.boot_reset_code)&&s.boot_reset_code>=0&&typeof s.boot_reset==='string'&&s.boot_reset.length>0;
  const running=Number.isInteger(s.uptime_ms)&&s.uptime_ms>=0?'；本次运行 '+Math.floor(s.uptime_ms/1000)+' 秒':'';
  el('bootDetails').textContent=known?'上次启动原因：'+s.boot_reset+running:'上次启动原因：等待读取。';
  // Ordinary power-on, external reset and deep-sleep wake stay in diagnostics.
  // Other reason text comes from the device; this display never starts actions.
  const attention=known&&![1,2,8].includes(s.boot_reset_code);
  el('bootNotice').hidden=!attention;
  el('bootNotice').textContent=attention?'上次重启：'+s.boot_reset+'。这是启动原因记录，仍需确认原因。':'';
}
function expire(){expired=true;online=false;controls();el('status').textContent='页面已过期，请刷新后操作';el('status').className='status bad';message('设备会话已变化，旧页面不能发送指令。',true);}
function applyState(s){
  renderBoot(s);
  if(s.session!==session){expire();return false;}
  if(expired||typeof s.phase!=='string')return false;
  const previous=snapshot;
  snapshot=s;snapshotAt=Date.now();online=true;
  renderTemperatureSettings(s);
  const batchPhase=['preparing','pressing','holding','returning','settling','intermission','completed','cancelled','fault'].includes(s.phase);
  const batchProgress=batchPhase&&s.total_cycles===4&&Number.isInteger(s.completed_cycles)&&s.completed_cycles>=0&&s.completed_cycles<=4?'已完成 '+s.completed_cycles+'/4 · ':'';
  el('status').textContent=batchProgress+(phases[s.phase]||s.phase)+(s.cooling?' · 请等 2 秒':'');el('status').className='status'+(s.fault?' bad':'');
  const t=s.temperature;
  if(t&&t.valid&&Number.isFinite(t.celsius)){
    el('temperature').textContent=t.celsius.toFixed(1)+' ℃';
    el('measure').textContent='测量于 '+Math.max(0,Math.floor(Number(t.age)||0))+' 秒前';
  }else{el('temperature').textContent='— ℃';el('measure').textContent='温度无效或已过期'+(t&&t.error?' · '+t.error:'');}
  el('cloud').textContent='Blynk：'+(s.cloud||'未连接');
  el('position').textContent=s.pwm?'当前控制脉宽：'+s.pulse+' μs'+(s.recordable?'，可记录':'，正在到位'):'控制信号已停止；机械位置请现场观察。';
  el('calibration').textContent='松开位：'+(validPulse(s.release)?s.release+' μs':'未记录')+'；按压位：'+(validPulse(s.press)?s.press+' μs':'未记录');
  if(previous&&previous.phase==='calibrating'&&s.phase!=='calibrating'&&lastUserOp!=='cancel'){
    const mayHaveExpired=lastJogAt===null||Date.now()-lastJogAt>=15000;
    if(mayHaveExpired){
      el('leaseNotice').textContent='校准已结束：15 秒未继续手动调节会结束校准，有松开点时本机退回，否则只停控制信号。请观察摆臂；重新调节须再次手动点击。';lastJogAt=null;
    }
  }
  if(!stickyNotice){
    if(s.calibrated&&validPulse(s.release)&&validPulse(s.press))message('已保存：松开 '+s.release+' μs，按下 '+s.press+' μs。点“按一下”只执行一次往返。',false,false);
    else if(!s.calibrated)message('请先在下方完成两点校准并保存；正式按压保持禁用。',false,false);
  }
  controls();return true;
}
function offline(){online=false;controls();el('status').textContent='离线 · 请连接 ESP32-Servo';el('status').className='status bad';message('暂时未确认状态；请观察摆臂。恢复后只查询状态，不会重发动作。',true);}
async function readState(){
  if(reading||expired||inFlight)return;reading=true;const revision=actionRevision;
  const abort=new AbortController(),timeout=setTimeout(()=>abort.abort(),4500);
  try{const r=await fetch('/state',{cache:'no-store',signal:abort.signal});if(!r.ok)throw new Error();const s=await r.json();if(revision===actionRevision)applyState(s);}
  catch(e){if(revision===actionRevision)offline();}finally{clearTimeout(timeout);reading=false;}
}
function newRequest(expires){
  const unique=typeof crypto!=='undefined'&&crypto.randomUUID?crypto.randomUUID():Date.now().toString(36)+'-'+(++requestCounter)+'-'+Math.random().toString(36).slice(2);
  return session+'-'+unique+'-'+expires;
}
async function action(op,pulse,modeIntent=null){
  const age=Date.now()-snapshotAt;
  if(!snapshot||!Number.isInteger(snapshot.now)||snapshot.now<0||snapshot.now>4294967295||age<0||age>=10000){
    message('状态已过期，正在重新读取；确认新状态后请再手动点击一次。',true);readState();return;
  }
  if(modeIntent?!modeIntentAvailable(modeIntent.mode):!available(op))return;
  let settings=null,preservedTemperatureDraft=null;
  if(op==='temperature_settings'){
    const checked=modeIntent?{values:modeIntent}:temperatureValues();if(checked.error){temperatureNotice(checked.error,true);return;}settings=checked.values;
    if(modeIntent&&temperatureDirty)preservedTemperatureDraft=Object.fromEntries(temperatureFields.filter(id=>id!=='tcMode').map(id=>[id,el(id).value]));
    if(checked.off_only){const fields=temperatureFormValues(temperatureControl());if(temperatureFields.some(id=>id!=='tcMode'&&el(id).value!==fields[id]))preservedTemperatureDraft=Object.fromEntries(temperatureFields.filter(id=>id!=='tcMode').map(id=>[id,el(id).value]));}
  }
  if(op==='jog'&&!validPulse(pulse)){message('请输入 1000–2000 之间的整数。',true);return;}
  const expires=String((snapshot.now+10000)>>>0),request=newRequest(expires),body=new URLSearchParams({token,session,request,op,expires});if(op==='jog')body.set('pulse',String(pulse));
  if(settings)for(const [key,value] of Object.entries(settings))body.set(key,String(value));
  if(settings)temperatureNotice('正在保存温度设置…');
  const sentAt=Date.now();lastUserOp=op;inFlight=true;++actionRevision;controls();message('正在发送本次指令…');
  const abort=new AbortController(),timeout=setTimeout(()=>abort.abort(),5000);
  try{
    const r=await fetch('/action',{method:'POST',body,cache:'no-store',signal:abort.signal});
    const s=await r.json();
    if(r.status===403){expire();return;}
    if(!applyState(s))return;
    if(s.request!==request){if(settings)temperatureNotice('保存未确认：回执未匹配，不会自动重发。',true);message('未收到与本次指令匹配的回执；只查询状态，不自动重发。',true);return;}
    const result=s.result;
    const rejections={busy:'设备正忙或仍在 2 秒冷却中；请等状态恢复后再手动点击。',stale:'本次请求已过期；请确认新状态后再手动点击，不会自动重发。',full:'短时间请求过多；请稍等约 15 秒后再手动点击，没有排队。',invalid:'输入或请求格式无效；请确认位置为 1000–2000 之间的整数。',invalid_settings:'温度设置超出范围或缺少参数；请检查阈值、持续分钟、次数、间隔和模式。',commissioning_required:'当前构建未开放实际补按，请选择关闭或试运行。',storage_error:'保存失败，当前配置未改变；请查看状态再手动保存。',uncalibrated:'尚未保存有效的两点校准，请先完成校准。',fault:'控制故障；请现场检查摆臂与供电。'};
    if(!r.ok){
      const offWarning=settings&&settings.mode==='off'?temperatureOffWarning(temperatureControl(s)):'';
      const explanation=offWarning||(settings&&result==='invalid'?'请检查温度、分钟、次数和模式范围。':settings&&['mode_unavailable','actuation_unavailable','unsupported_mode'].includes(result)?'当前构建未开放实际补按，请选择关闭或试运行。':rejections[result]||'请查看设备状态后再手动操作。');
      if(settings)temperatureNotice((result==='storage_error'?'':'保存未接受：')+explanation+' 不会自动重发。',true);
      message('本次指令未接受：'+explanation,true);
    }
    else if(result==='completed')message('本次按压流程完成；暖气是否响应、是否到最暖档请现场确认。');
    else if(result==='accepted'){
      if(settings){
        temperatureDirty=false;renderTemperatureSettings(s);
        const saved=temperatureResume(temperatureControl(s)),remembered=!!saved&&saved.saved_mode===settings.mode&&saved.resume_state==='restored';
        let notice=settings.mode==='on'?'温度设置已保存；已允许低温补按，实际模式达到条件时会按'+settings.press_count+'次。':settings.mode==='off'?'温度设置已保存；补按已关闭，低温提醒仍按提醒参数工作。':'温度设置已保存；试运行只记录计划，不驱动舵机。';
        if(remembered)notice+=settings.mode==='off'?'关闭模式已记住，重启保持关闭。':'模式已记住，重启恢复后仍需完整低温计时，不补旧批次。';
        if(preservedTemperatureDraft){for(const [id,value] of Object.entries(preservedTemperatureDraft))el(id).value=value;temperatureDirty=true;notice+='其余数字草稿尚未保存。';}
        temperatureNotice(notice);
      }
      if(op==='jog'){lastJogAt=sentAt;el('leaseNotice').textContent='校准保持已开始：15 秒内可继续手动微调；没有新的手动调节会结束校准，页面不会自动续期。';}
      if(op==='cancel')lastJogAt=null;
      message(settings?'温度设置已保存；请查看温度状态。':op==='warmest'?'4次流程已接收，请观察完成次数；断网后本机继续，可取消并终止余下次数。':op==='press'?'指令已接收，请观察按压与退回状态。':op==='cancel'?(s.total_cycles===4?'取消已接收，将终止余下次数并退回；请观察摆臂和状态。':'取消已接收，请观察位置与状态。'):op==='save'?'校准已保存。':op==='jog'?'位置指令已接收；请观察控制脉宽与摆臂。15 秒不再手动调节将结束校准，有松开点时退回。':'指令已接收，请观察位置与状态。');
    }
    else if(result==='duplicate')message('这是已处理的同一请求，没有再次动作。');
    else message('本次回执：'+(result||'已收到，继续查看设备状态')+'。');
  }catch(e){if(settings)temperatureNotice('保存结果未确认；恢复后只查询，不会自动重发。',true);offline();}
  finally{clearTimeout(timeout);inFlight=false;controls();if(!online&&!expired)readState();}
}
el('press').addEventListener('click',()=>action('press'));
el('warmest').addEventListener('click',()=>action('warmest'));
el('cancel').addEventListener('click',()=>action('cancel'));
el('jog').addEventListener('click',()=>action('jog',el('pulse').value));
function nudge(delta){if(!available('jog')||!validPulse(el('pulse').value))return;const pulse=Number(el('pulse').value)+delta;if(pulse<1000||pulse>2000)return;el('pulse').value=String(pulse);action('jog',pulse);}
el('minus').addEventListener('click',()=>nudge(-5));el('plus').addEventListener('click',()=>nudge(5));
el('pulse').addEventListener('input',controls);
el('markRelease').addEventListener('click',()=>action('mark_release'));
el('markPress').addEventListener('click',()=>action('mark_press'));
el('save').addEventListener('click',()=>action('save'));
for(const id of temperatureFields){el(id).addEventListener('input',editTemperatureSettings);el(id).addEventListener('change',editTemperatureSettings);}
el('tcSave').addEventListener('click',()=>action('temperature_settings'));


// Presentation and read-only history. The motor/request path above is shared
// with v15; navigation and browser preferences never create an action intent.
const browserUI=typeof document.querySelectorAll==='function';
let activeTab='home',uiLanguage='bi',uiTheme='system',editorField=null,noticeDismissed=false,modeIntentSeen=false;
let historyData=null,historyAt=0,historyReading=false,historyLastAttempt=0,historyError='',historySelected=null;
const dynamicText=new Map();
function storageGet(key,fallback){try{return window.localStorage.getItem(key)||fallback;}catch(e){return fallback;}}
function storageSet(key,value){try{window.localStorage.setItem(key,value);}catch(e){/* Private browsing may disable preference persistence. */}}
function modeIntentAvailable(mode){
  const c=temperatureControl();
  return ['off','preview','on'].includes(mode)&&!!c&&temperatureModeEditable()&&
    (!temperaturePendingIdle()||mode==='off')&&(mode!=='on'||c.actuation_available);
}
function quickMode(mode){
  if(!modeIntentAvailable(mode))return;
  const c=temperatureControl();
  if(c.mode===mode&&c.saved_mode===mode&&c.resume_state==='restored')return;
  modeIntentSeen=true;
  return action('temperature_settings',undefined,temperatureSavedValues(c,mode));
}
const englishExact={
 '待命':'Ready','准备松开位':'Preparing open position','按压':'Pressing','短暂停留':'Holding','返回':'Returning','返回稳定中':'Settling','等待下一次':'Between presses','按压流程完成':'Press sequence complete','已取消 / 校准已结束，请观察松开情况':'Cancelled / calibration ended; check release','正在校准':'Calibrating','控制故障，请现场检查':'Control fault; inspect the device',
 '正在连接，只读取状态…':'Connecting; reading state only…','正在检查':'Checking','已连接':'Connected','未连接':'Not connected','离线':'Offline','等待读取':'Waiting for device','待命 · 请等 2 秒':'Ready; wait 2 seconds',
 '页面已过期，请刷新后操作':'This page expired. Reload before operating.','设备会话已变化，旧页面不能发送指令。':'The device session changed. This old page cannot send commands.',
 '离线 · 请连接 ESP32-Servo':'Offline · Connect to ESP32-Servo','暂时未确认状态；请观察摆臂。恢复后只查询状态，不会重发动作。':'Device state is unconfirmed; observe the arm. Reconnection only reads state and never resends an action.',
 '尚未输入位置；请先填入你已确定可安全到达的值。':'Enter a pulse you have confirmed is safe to reach.','输入有效；点“移动到此值”后才会移动。':'Valid pulse. Tap Move to move the arm.','输入无效：请填 1000–2000 之间的整数；原 09 的 0–100 刻度需要先换算。':'Enter an integer from 1000 to 2000 μs. The old 0–100 scale must be converted first.',
 '控制信号已停止；机械位置请现场观察。':'PWM is stopped; check the physical position.','控制信号尚未启动。':'PWM has not started.','未校准时，正式按压不可用。':'Pressing is unavailable until calibration is saved.',
 '校准每次手动调节后最多保持 15 秒；页面不会自动续期。':'Calibration holds for up to 15 seconds after each manual adjustment. This page never renews it automatically.',
 '校准保持已开始：15 秒内可继续手动微调；没有新的手动调节会结束校准，页面不会自动续期。':'Calibration hold started. Adjust manually within 15 seconds; otherwise it ends. The page never extends the hold automatically.',
 '校准已结束：15 秒未继续手动调节会结束校准，有松开点时本机退回，否则只停控制信号。请观察摆臂；重新调节须再次手动点击。':'Calibration ended after 15 seconds without a manual adjustment. A recorded open point is used to return; otherwise PWM only stops. Observe the arm before another manual move.',
 '正在保存温度设置…':'Saving temperature settings…','修改不会自动保存。':'Changes do not save automatically.','设置来自设备；修改后需点击保存，不会自动保存。':'Values come from the device. Save numeric changes to apply them.',
 '正在发送本次指令…':'Sending this command…','状态已过期，正在重新读取；确认新状态后请再手动点击一次。':'State expired; reading fresh state. Click again manually after it is confirmed.',
 '保存未确认：回执未匹配，不会自动重发。':'Save unconfirmed: receipt identity did not match. No automatic resend.','未收到与本次指令匹配的回执；只查询状态，不自动重发。':'No matching receipt for this command. Only state is queried; the command is not resent.',
 '保存结果未确认；恢复后只查询，不会自动重发。':'Save result is unknown. Reconnection queries state only; it never resends the save.',
 '设备正忙或仍在 2 秒冷却中；请等状态恢复后再手动点击。':'The device is busy or in its 2-second cooldown. Wait for fresh state, then click manually.',
 '本次请求已过期；请确认新状态后再手动点击，不会自动重发。':'This request expired. Confirm fresh state and click manually; no automatic resend.',
 '短时间请求过多；请稍等约 15 秒后再手动点击，没有排队。':'Too many recent requests. Wait about 15 seconds and click manually. Nothing is queued.',
 '输入或请求格式无效；请确认位置为 1000–2000 之间的整数。':'Invalid input or request. Position must be an integer from 1000 to 2000 μs.',
 '温度设置超出范围或缺少参数；请检查阈值、持续分钟、次数、间隔和模式。':'Temperature settings are missing or out of range. Check the thresholds, duration, count, interval and mode.',
 '当前构建未开放实际补按，请选择关闭或试运行。':'This build does not allow real automatic pressing. Choose Off or Preview.',
 '保存失败，当前配置未改变；请查看状态再手动保存。':'Storage verification failed. Check runtime and saved mode before saving manually again.',
 '尚未保存有效的两点校准，请先完成校准。':'No valid two-point calibration is saved. Complete calibration first.',
 '控制故障；请现场检查摆臂与供电。':'Control fault. Inspect the arm and power supply.',
 '请查看设备状态后再手动操作。':'Check device state before another manual action.','本次按压流程完成；暖气是否响应、是否到最暖档请现场确认。':'Press sequence complete. Verify the heater response and level in person.',
 '4次流程已接收，请观察完成次数；断网后本机继续，可取消并终止余下次数。':'Four-press sequence accepted. Watch the count; it continues locally if disconnected. Cancel ends the remaining presses.',
 '指令已接收，请观察按压与退回状态。':'Command accepted. Observe pressing and return.','温度设置已保存；请查看温度状态。':'Temperature settings saved. Check the control status.',
 '校准已保存。':'Calibration saved.','指令已接收，请观察位置与状态。':'Command accepted. Observe position and state.','这是已处理的同一请求，没有再次动作。':'This same request was already handled. No additional action was started.',
 '位置指令已接收；请观察控制脉宽与摆臂。15 秒不再手动调节将结束校准，有松开点时退回。':'Position command accepted. Observe pulse and arm. Calibration ends after 15 seconds without a manual adjustment and returns if an open point exists.',
 '取消已接收，将终止余下次数并退回；请观察摆臂和状态。':'Cancel accepted. Remaining presses stop and a return is requested; observe the arm.',
 '取消已接收，请观察位置与状态。':'Cancel accepted. Observe position and state.',
 '本次补按已关闭，但本次设置未保存成功；重启仍使用上次成功保存的关闭模式和参数。':'Automatic pressing is off now, but this save failed. Restart uses the last successfully saved Off mode and parameters.',
 '正在准备补按，当前只能选择关闭并保存；其它参数请等设备空闲后再保存。':'An automatic batch is being prepared. Only saving Off is allowed now; save other parameters when idle.',
 '设备尚未提供可用的温度设置。':'The device has not supplied valid temperature settings.','请选择关闭、试运行或实际补按模式。':'Select Off, Preview or Actual Reheat.','当前构建不允许实际补按，请选择关闭或试运行。':'Real automatic pressing is unavailable in this build. Select Off or Preview.',
 '正在读取实际补按是否可用…':'Checking automatic pressing availability…','等待读取温度设置…':'Reading temperature settings…','当前补按关闭；成功保存关闭后，重启保持关闭。':'Automatic pressing is off. A successfully saved Off mode stays off after restart.',
 '试运行已恢复，重新完整低温计时，只记录计划，不驱动舵机。':'Preview restored. A new full low-temperature window records a plan without moving the servo.',
 '当前构建未开放实际补按，不能执行。':'This build does not allow actual automatic pressing.',
 '恢复等待已结束，仍需重新满足完整连续低温条件，不补做旧批次。':'The interval ended. A complete new low-temperature window is still required; old batches are not resumed.',
 '上次保存的设置未能确认，请检查当前参数并重新保存；不会续做旧批次。':'Saved configuration could not be verified. Check the parameters and save again. Old batches are not resumed.',
 '旧版本只恢复参数，本次补按保持关闭。若希望实际补按，请重新选择并保存一次，之后重启才会恢复。':'Legacy settings restored parameters only; automatic pressing remains off. Explicitly save a mode once to remember it across restarts.',
 '启动恢复状态尚未确认，请查看设备状态；不能确认下次启动模式。':'Restart state is unconfirmed. Check device state; the next startup mode is not confirmed.',
 '已修改，尚未保存。':'Edited, not saved.','其余数字草稿尚未保存。':'Other numeric drafts remain unsaved.',
 '已修改，尚未保存；当前仍按已保存的实际补按参数运行。':'Unsaved edits. Automatic pressing still uses the saved parameters.',
 '已修改，尚未保存；试运行只记录计划，不驱动舵机。':'Unsaved edits. Preview records plans without moving the servo.',
 '已修改，尚未保存；关闭模式不补按，低温提醒独立工作。':'Unsaved edits. Off prevents automatic pressing; alerts remain independent.',
 '准备期间可先关闭补按；本次沿用设备当前参数，其余数字草稿保留待稍后保存。':'During preparation, Off can be saved using current device parameters. Other numeric drafts are retained.',
 '当前模式：':'Mode: ','关闭（不补按）':'Off (no reheat)','试运行（不驱动舵机）':'Preview (no motion)','实际补按（会按键）':'Actual Reheat','实际补按（当前构建不可用）':'Actual Reheat (unavailable)',
 '低温补按已关闭':'Automatic reheat is off','补按间隔保护：等待结束后重新检测低温':'Interval protection: observe low temperature again when it ends','补按间隔等待，之后重新检测低温':'Waiting for the interval, then a new low-temperature window','试运行：间隔等待，之后重新检测低温':'Preview: interval wait, then a new observation window',
 '正在验证本轮补按存储；可取消或关闭':'Verifying the batch journal; Cancel or save Off is available','正在观察连续低温':'Observing continuous low temperature','试运行：正在观察连续低温':'Preview: observing continuous low temperature','等待低于补按阈值':'Waiting below the reheat threshold','试运行：等待低于补按阈值':'Preview: waiting below the threshold','等待有效的新室温':'Waiting for a fresh valid temperature','上次请求未执行；新一轮重新检测，不补发旧请求':'Last request was not executed. A new window is required; old requests are not resent','上一轮已处理，间隔结束后重新累计低温时间':'Last window handled; observe a new full window after the interval',
 '温度设置已保存；补按已关闭，低温提醒仍按提醒参数工作。':'Settings saved. Reheat is off; temperature alerts still use their saved rule.',
 '温度设置已保存；试运行只记录计划，不驱动舵机。':'Settings saved. Preview records plans without moving the servo.',
 '关闭模式已记住，重启保持关闭。':'Off is remembered and stays off after restart.','模式已记住，重启恢复后仍需完整低温计时，不补旧批次。':'Mode remembered. Restart still needs a full new low-temperature window and never resumes old batches.',
 '实际补按已启用；修改参数或关闭模式后也需手动保存。':'Actual reheat is enabled. Numeric drafts need Save.','选择实际补按后，点击“保存并启用实际补按”才会启用。':'Select Actual Reheat to save and enable it.','当前构建未开放实际补按，仅可选择关闭或试运行。':'This build supports Off and Preview only.',
 '温度设置已保存；已允许低温补按，实际模式达到条件时会按':'Settings saved. Actual reheat will press ','保存并启用实际补按':'Save & Enable Reheat','保存温度设置':'Save Parameters','保存未接受：':'Save rejected: ','本次指令未接受：':'Command rejected: ','不会自动重发。':'No automatic resend.','本次回执：':'Receipt: ','已收到，继续查看设备状态':'Received; keep checking device state',
 '控制故障，实际补按不能执行；请检查设备':'Control fault; actual reheat cannot run. Inspect the device','补按已关闭':'Reheat is off','已关闭':'Off','关闭':'Off','试运行':'Preview','实际补按':'Actual Reheat','保存模式':'Saved mode','当前调试版未开放实际自动补按':'Automatic pressing is unavailable in this build','未记录':'Not recorded','已记住：':'Remembered: ','恢复等待剩余':'Interval remaining: ','分':'m ','秒':'s','分钟':' min','当前控制脉宽：':'Control pulse: ','，可记录':'; ready to mark','，正在到位':'; moving to position','松开位：':'Open: ','按压位：':'Press: ','测量于 ':'Measured ',' 秒前':' seconds ago','温度无效或已过期':'Temperature invalid or stale','上次启动原因：':'Last reset: ','；本次运行 ':'; uptime ','上次重启：':'Last restart: ','。这是启动原因记录，仍需确认原因。':'. This is the recorded cause; investigate before concluding.','上电类复位':'Power-on reset','欠压复位':'Brownout reset','软件复位':'Software reset','外部复位':'External reset','请等 2 秒':'Wait 2 seconds','已完成 ':'Completed ',' · 每批':' · Batch: ','次 · 间隔结束后重新检测低温':' presses; new low window after the interval',' · 低温已持续':' · Low for ',' · 试运行计划计数 ':' · Preview plans: ','次。':' times when its condition is met.','已保存：松开 ':'Saved Open: ','，按下 ':', Press: ','。点“按一下”只执行一次往返。':'. Press Once performs one round trip.',
 '提醒阈值':'Alert threshold: ','补按阈值':'Reheat threshold: ','提醒持续时间':'Alert duration: ','补按持续时间':'Reheat duration: ','计划次数':'Press count: ','最短间隔':'Minimum interval: ','请输入5–30℃，最多1位小数。':'enter 5–30°C, at most one decimal place.','请输入':'enter ','之间的整数。':'as an integer.','；正在确认时间与补按间隔，结束后仍需重新连续低温':'; checking time and interval. After waiting, observe low temperature for another ','后恢复':' before observing again','；':' ; ','，':', ','。':'. '
};
Object.assign(englishExact,{
 '复位原因未确定':'Reset cause undetermined','外部复位引脚':'External reset pin','软件复位，触发原因待查':'Software reset; trigger unconfirmed','异常或崩溃复位':'Panic or crash reset','中断看门狗复位':'Interrupt watchdog reset','任务看门狗复位':'Task watchdog reset','其他看门狗复位':'Other watchdog reset','深度睡眠唤醒':'Deep-sleep wake','系统记录为欠压复位':'System recorded a brownout reset','SDIO复位':'SDIO reset','USB外设复位':'USB peripheral reset','JTAG复位':'JTAG reset','eFuse错误复位':'eFuse error reset','系统记录为电源毛刺复位':'System recorded a power-glitch reset','CPU锁死或双重异常复位':'CPU lockup or double-exception reset','未识别的复位类型':'Unrecognized reset type','开关和模式选择立即保存，数字参数修改需单独保存。':'Switches and mode choices save immediately. Save numeric changes separately.'
});
Object.assign(englishExact,{
 '请先在下方完成两点校准并保存；正式按压保持禁用。':'Complete and save two-point calibration in Advanced; pressing remains disabled.',
 '请检查温度、分钟、次数和模式范围。':'Check temperature, duration, count and mode ranges.',
 '正在确认本轮补按，尚未开始；可取消本次动作，或选择关闭并保存。':'Verifying this batch before motion; Cancel or save Off is available.',
 '正在处理本轮补按，动作状态以上方为准。':'Processing this batch; check the action status.'
});
const englishParts=Object.entries(englishExact).sort((a,b)=>b[0].length-a[0].length);
function english(text){
  if(englishExact[text])return englishExact[text];
  let value=String(text);
  if(/^本次补按已临时关闭/.test(value))return 'Automatic pressing is off now, but saving Off failed. Restart may restore the previously saved '+({off:'Off',preview:'Preview',on:'Actual Reheat'}[(temperatureControl()||{}).saved_mode]||'mode')+'. Wait until idle and explicitly save Off again.';
  if(/^本次设置未能确认保存/.test(value))return 'This save could not be verified. Check runtime mode; restart may restore the previous saved mode. Save manually when idle.';
  if(/^正在确认本轮补按/.test(value))return 'Verifying this automatic batch. It has not started; Cancel or save Off is available.';
  if(/^正在处理本轮补按/.test(value))return 'Processing this automatic batch. Check the action status above.';
  if(/^已选择实际补按/.test(value))return 'Actual Reheat selected but not enabled. Save the mode to apply and remember it.';
  if(/^已选择关闭/.test(value))return 'Off selected but not saved. Actual Reheat remains enabled until saving succeeds.';
  if(/^已选择试运行/.test(value))return 'Preview selected but not saved. Actual Reheat remains enabled until saving succeeds.';
  for(const [cn,en]of englishParts)value=value.split(cn).join(en);
  // Unknown device detail remains available as a code rather than mistranslated intent.
  return value;
}
function textPair(cn,en){return uiLanguage==='en'?en:uiLanguage==='zh'?cn:cn+' · '+en;}
function dynamicLocalized(id){
  const node=el(id);if(!node)return;
  const old=dynamicText.get(id);let raw=node.textContent||'';
  if(old&&raw===old.shown)raw=old.raw;
  const en=english(raw),shown=uiLanguage==='zh'||en===raw?raw:uiLanguage==='en'?en:raw+'\n'+en;
  node.textContent=shown;dynamicText.set(id,{raw,shown});
}
function restoreDynamicSource(){for(const [id,value]of dynamicText){const node=el(id);if(node)node.textContent=value.raw;}dynamicText.clear();}
function safeAttr(node,name,value){if(node&&typeof node.setAttribute==='function')node.setAttribute(name,value);}
function updateFooterSize(){if(!browserUI)return;const h=el('appFooter').getBoundingClientRect().height;document.documentElement.style.setProperty('--footer-height',Math.ceil(h)+'px');}
function effectiveTheme(){return uiTheme==='system'?(typeof window.matchMedia==='function'&&window.matchMedia('(prefers-color-scheme: dark)').matches?'dark':'light'):uiTheme;}
function setLanguage(value){
  if(!['bi','zh','en'].includes(value))return;
  uiLanguage=value;storageSet('vita-heater-language',value);
  if(browserUI){safeAttr(document.documentElement,'data-lang',value);safeAttr(document.documentElement,'lang',value==='en'?'en':'zh-CN');restoreDynamicSource();renderUi();drawCharts();}
}
function setTheme(value){
  if(!['system','light','dark'].includes(value))return;
  uiTheme=value;storageSet('vita-heater-theme',value);
  if(browserUI){safeAttr(document.documentElement,'data-theme',effectiveTheme());renderUi();drawCharts();}
}
function switchTab(value){
  if(!['home','settings','advanced'].includes(value))return;
  activeTab=value;
  for(const tab of ['home','settings','advanced']){
    el(tab+'Page').hidden=tab!==value;
    const button=el('nav'+tab[0].toUpperCase()+tab.slice(1));button.className='nav-button'+(tab===value?' active':'');
    safeAttr(button,'aria-current',tab===value?'page':'false');
  }
  el('homeHeader').hidden=value!=='home';
  if(browserUI){window.scrollTo?.({top:0,behavior:'auto'});if(value==='home'){maybeReadHistory();drawCharts();}updateFooterSize();}
}
function modeLabel(mode){return {off:textPair('关闭 · 不补按','Off'),preview:textPair('试运行','Preview'),on:textPair('实际补按','Actual Reheat')}[mode]||'—';}
function renderUi(){
  if(!browserUI)return;
  const c=temperatureControl(),s=snapshot;
  el('languageShort').textContent=uiLanguage==='zh'?'中文':uiLanguage==='en'?'EN':'中 / EN';
  el('languageValue').textContent=uiLanguage==='bi'?'中文 / English':uiLanguage==='zh'?'中文':'English';
  el('themeValue').textContent=uiTheme==='system'?textPair('跟随系统','System'):uiTheme==='dark'?textPair('深色','Dark'):textPair('浅色','Light');
  el('themeIcon').src=effectiveTheme()==='dark'?'/assets/icon-sun.svg':'/assets/icon-moon.svg';
  for(const id of ['autoSwitch','settingsAutoSwitch']){
    const node=el(id);node.disabled=!temperatureModeEditable()||(temperaturePendingIdle()&&(!c||c.mode==='off'))||(!c||(!c.actuation_available&&c.mode!=='on'));
    safeAttr(node,'aria-checked',c&&c.mode==='on'?'true':'false');safeAttr(node,'data-pending',inFlight?'true':'false');
  }
  const fieldMap={boostCValue:'tcBoostC',alertCValue:'tcAlertC',boostMinutesValue:'tcBoostMinutes',alertMinutesValue:'tcAlertMinutes',pressCountValue:'tcPressCount',cooldownValue:'tcCooldownMinutes'};
  for(const [id,field]of Object.entries(fieldMap)){const value=el(field).value||'—';el(id).textContent=!c?'—':field.endsWith('C')?value+' ℃':field==='tcPressCount'?textPair(value+'次',value+' presses'):textPair(value+'分钟',value+' min');}
  el('modeValue').textContent=c?modeLabel(c.mode):'—';
  el('alertSummary').textContent=c?(el('tcAlertC').value||'—')+' ℃':'—';
  el('autoSummary').innerHTML=c?makeLabel('低于 '+(c.boost_c10/10).toFixed(1)+'℃持续'+c.boost_minutes+'分钟后补按'+c.press_count+'次','Below '+(c.boost_c10/10).toFixed(1)+'°C for '+c.boost_minutes+' min · '+c.press_count+' presses'):makeLabel('正在读取补按规则…','Reading reheat rule…');
  const warning=c?temperatureOffWarning(c):'';el('autoWarning').hidden=!warning;el('autoWarning').textContent=warning?textPair(warning,english(warning)):'';
  el('releaseValue').textContent=s&&validPulse(s.release)?s.release+' μs':'— μs';el('pressValue').textContent=s&&validPulse(s.press)?s.press+' μs':'— μs';
  el('deviceDot').className='dot'+(online&&!expired?' online':'');el('deviceConnection').innerHTML=online&&!expired?makeLabel('设备已连接','Device Online'):makeLabel(expired?'页面已过期':'设备未连接',expired?'Page Expired':'Device Offline');
  el('cloud').textContent='Blynk · '+(s&&s.cloud==='已连接'?(uiLanguage==='en'?'Connected':'已连接'):(uiLanguage==='en'?'Offline':'离线'));
  const t=s&&s.temperature;
  if(t&&t.valid&&Number.isFinite(t.celsius)){el('temperature').innerHTML=t.celsius.toFixed(1)+'<small>°C</small>';const cool=c&&t.celsius<c.boost_c10/10;el('comfortText').textContent=cool?textPair('偏凉','Cool'):textPair('已达阈值','At threshold');}
  else{el('temperature').textContent='— ℃';el('comfortText').textContent=textPair('等待测量','Awaiting reading');}
  el('measure').textContent=t&&t.valid&&Number.isFinite(t.celsius)?textPair(Math.max(0,Math.floor(t.age||0))+'秒前','Updated '+Math.max(0,Math.floor(t.age||0))+'s ago'):textPair('温度无效或已过期','Invalid or stale reading')+(t&&t.error?' · '+t.error:'');
  el('tcAvailability').textContent=textPair('开关和模式选择立即保存，数字参数修改需单独保存。','Switches and mode choices save immediately. Save numeric changes separately.');
  el('inputHint').hidden=!(el('pulse').value&&(!validPulse(el('pulse').value)||!available('jog')));
  el('leaseNotice').hidden=!(s&&(s.phase==='calibrating'||lastJogAt!==null));
  el('pulse').placeholder=uiLanguage==='en'?'Enter manually':uiLanguage==='zh'?'请手动输入':'请手动输入 / Enter manually';
  el('draftBar').hidden=!temperatureDirty;
  const active=!!s&&(s.pwm||s.busy||s.phase==='calibrating'||(c&&c.auto_pending));
  const attention=!!s&&(!s.calibrated||s.fault)||expired||(!online&&!!s)||(c&&['storage_error','invalid_config','unsaved'].includes(c.resume_state));
  if(c&&['storage_error','invalid_config','unsaved'].includes(c.resume_state))el('runtimeDetails').open=true;
  el('actionDock').hidden=!active&&!attention&&(!stickyNotice||noticeDismissed);
  el('cancel').hidden=!active;
  el('dismissNotice').hidden=active||attention;
  el('tcSettingsNotice').hidden=!temperatureNoticeSticky&&!temperatureDirty;
  for(const id of ['notice','status','position','calibration','leaseNotice','inputHint','bootDetails','bootNotice','tcRuntimeStatus','tcResumeStatus','tcSettingsNotice','tcSave'])dynamicLocalized(id);
  for(const [button,field]of Object.entries({editBoostC:'tcBoostC',editBoostMinutes:'tcBoostMinutes',editAlertC:'tcAlertC',editAlertMinutes:'tcAlertMinutes',editPressCount:'tcPressCount',editCooldown:'tcCooldownMinutes'}))el(button).disabled=el(field).disabled;
  el('modeButton').disabled=!temperatureModeEditable();
  if(editorField)el('editorDone').disabled=!temperatureEditable();
  updateFooterSize();
}
const uiOriginal={controls,applyState,message,temperatureNotice,offline,expire};
controls=function(){uiOriginal.controls();renderUi();};
message=function(text,bad=false,sticky=true){if(sticky)noticeDismissed=false;uiOriginal.message(text,bad,sticky);if(browserUI){dynamicLocalized('notice');renderUi();}};
temperatureNotice=function(text,bad=false,sticky=true){uiOriginal.temperatureNotice(text,bad,sticky);if(browserUI)dynamicLocalized('tcSettingsNotice');};
applyState=function(s){const ok=uiOriginal.applyState(s);if(ok&&modeIntentSeen&&temperatureControl(s)){el('tcMode').value=temperatureControl(s).mode;uiOriginal.controls();}if(browserUI){renderUi();if(ok)maybeReadHistory();}return ok;};
offline=function(){uiOriginal.offline();renderUi();};expire=function(){historyData=null;historyError='expired';uiOriginal.expire();renderUi();drawCharts();};
function makeLabel(cn,en){return '<b class="cn">'+cn+'</b><span class="en">'+en+'</span>';}
const editFields={tcBoostC:['温度阈值','Reheat Threshold',5,30,.1,'℃'],tcBoostMinutes:['持续低温时间','Low-temperature Duration',1,60,1,'分钟 / min'],tcAlertC:['低温提醒阈值','Alert Threshold',5,30,.1,'℃'],tcAlertMinutes:['提醒持续时间','Alert Duration',1,60,1,'分钟 / min'],tcPressCount:['每批补按次数','Presses per Automatic Batch',1,4,1,'次 / presses'],tcCooldownMinutes:['两批补按最短间隔','Minimum Batch Interval',10,180,1,'分钟 / min']};
function openEditor(field){
  if(!editFields[field]||!temperatureEditable())return;
  editorField=field;const [cn,en,min,max,step,unit]=editFields[field];
  el('editorTitle').innerHTML=makeLabel(cn,en);const input=el('editorValue');input.value=el(field).value;input.min=min;input.max=max;input.step=step;input.inputMode=step===.1?'decimal':'numeric';
  el('editorHint').textContent=textPair(min+'–'+max+' '+unit+'。完成后仍需点击保存参数。',min+'–'+max+' '+(field.endsWith('C')?'°C':field==='tcPressCount'?'presses':'min')+'. Done edits the draft; Save Parameters applies it.');
  el('editorShade').hidden=false;renderUi();input.focus?.();
}
function closeEditor(){el('editorShade').hidden=true;editorField=null;}
function acceptEditor(){
  if(!editorField||!temperatureEditable())return;
  const meta=editFields[editorField],raw=String(el('editorValue').value).trim(),n=Number(raw);
  if(!/^\d+(?:\.\d)?$/.test(raw)||!Number.isFinite(n)||n<meta[2]||n>meta[3]||(meta[4]===1&&!Number.isInteger(n))){el('editorHint').textContent=textPair('请输入范围内的有效数值。','Enter a valid value within the range.');return;}
  const field=editorField;el(field).value=meta[4]===.1?n.toFixed(1):String(n);closeEditor();editTemperatureSettings({target:el(field)});renderUi();
}
function openChoices(kind){
  const options=kind==='language'?[['bi','中文 / English','Bilingual'],['zh','简体中文','Chinese'],['en','English','English']]:kind==='theme'?[['system','跟随系统','System'],['light','浅色','Light'],['dark','深色','Dark']]:[['off','关闭 · 不补按','Off'],['preview','试运行 · 只记录计划','Preview · No motion'],['on','实际补按','Actual Reheat']];
  if(kind==='mode'&&!temperatureModeEditable())return;
  el('choiceTitle').innerHTML=kind==='language'?makeLabel('界面语言','Language'):kind==='theme'?makeLabel('主题模式','Theme'):makeLabel('补按策略','Reheat Strategy');
  el('choiceItems').innerHTML='';
  for(const [value,cn,en]of options){const button=document.createElement('button');button.type='button';button.className='choice-button'+((kind==='language'?uiLanguage:kind==='theme'?uiTheme:(temperatureControl()||{}).mode)===value?' selected':'');button.innerHTML='<span class="label">'+makeLabel(cn,en)+'</span>';if(kind==='mode')button.disabled=!modeIntentAvailable(value);button.addEventListener('click',()=>{el('choiceShade').hidden=true;if(kind==='language')setLanguage(value);else if(kind==='theme')setTheme(value);else quickMode(value);});el('choiceItems').appendChild(button);}
  el('choiceShade').hidden=false;
}
function validateHistory(h){
  if(!h||h.session!==session||!Number.isInteger(h.now_ms)||h.now_ms<0||h.now_ms>4294967295||h.interval_seconds!==60||!Number.isFinite(h.recorded_seconds)||h.recorded_seconds<0||h.recorded_seconds>86400||!Array.isArray(h.points)||h.points.length>1440)return false;
  let previous=Infinity;
  for(const p of h.points){if(!Array.isArray(p)||p.length!==2||!Number.isFinite(p[0])||p[0]<0||p[0]>86460||p[0]>previous||(p[1]!==null&&(!Number.isFinite(p[1])||p[1]<-55||p[1]>125)))return false;previous=p[0];}
  return true;
}
async function readHistory(){
  if(historyReading||expired||!online||!browserUI)return;
  historyReading=true;historyLastAttempt=Date.now();const started=historyLastAttempt;
  const abort=new AbortController(),timer=setTimeout(()=>abort.abort(),4500);
  try{const response=await fetch('/history',{cache:'no-store',signal:abort.signal});if(!response.ok)throw Error('history');const h=await response.json();if(expired)return;if(h&&h.session!==session){expire();return;}if(!validateHistory(h))throw Error('history-format');historyData=h;historyAt=started;historyError='';historySelected=null;}
  catch(e){historyError='unavailable';}
  finally{clearTimeout(timer);historyReading=false;drawCharts();}
}
function maybeReadHistory(){if(browserUI&&!historyReading&&(activeTab==='home'||!el('chartShade').hidden)&&Date.now()-historyLastAttempt>=60000)readHistory();}
function historyMessage(){
  if(historyError)return historyError==='expired'?textPair('设备会话已变化，请刷新页面','Device session changed; reload this page'):textPair('历史暂不可用，稍后重试','History unavailable; retrying later');
  if(!historyData)return textPair('正在读取真实温度历史…','Reading recorded temperature…');
  const valid=historyData.points.filter(p=>p[1]!==null).length;
  const m=Math.floor(historyData.recorded_seconds/60),durationCN=m>=60?Math.floor(m/60)+'小时'+(m%60?m%60+'分钟':''):m<1?'<1分钟':m+'分钟',durationEN=m>=60?Math.floor(m/60)+'h'+(m%60?' '+m%60+'m':''):m<1?'<1 min':m+' min';
  return valid?textPair('已记录 '+durationCN+' · 每分钟均值','Recorded '+durationEN+' · Minute averages'):textPair('暂无有效历史 · 正在采集','No history yet · Collecting real readings');
}
function drawChart(id){
  const canvas=el(id);if(!canvas||typeof canvas.getContext!=='function')return;
  const rect=canvas.getBoundingClientRect();if(!rect.width||!rect.height)return;
  const ratio=Math.min(window.devicePixelRatio||1,2),w=rect.width,h=rect.height;canvas.width=Math.round(w*ratio);canvas.height=Math.round(h*ratio);
  const ctx=canvas.getContext('2d');if(!ctx)return;ctx.scale(ratio,ratio);ctx.clearRect(0,0,w,h);
  const dark=effectiveTheme()==='dark',muted=dark?'#b4c1df':'#64749a',grid=dark?'#3b4761':'#e6ecfb',blue=dark?'#dae6ff':'#4773ff';
  const left=35,right=10,top=12,bottom=25,pw=w-left-right,ph=h-top-bottom;
  const points=historyData?historyData.points:[],valid=points.filter(p=>p[1]!==null);
  let lo=16,hi=22;for(const p of valid){lo=Math.min(lo,Math.floor((p[1]-1)/2)*2);hi=Math.max(hi,Math.ceil((p[1]+1)/2)*2);}const range=hi-lo;
  ctx.font='10px -apple-system, sans-serif';ctx.textBaseline='middle';ctx.fillStyle=muted;ctx.strokeStyle=grid;ctx.lineWidth=.8;
  for(let i=0;i<=3;i++){const y=top+ph*i/3,value=hi-range*i/3;ctx.beginPath();ctx.moveTo(left,y);ctx.lineTo(w-right,y);ctx.stroke();ctx.fillText(Number(value.toFixed(1))+'°C',0,y);}
  ctx.textAlign='center';const reference=historyAt||Date.now();for(let i=0;i<=6;i++){const x=left+pw*i/6,d=new Date(reference-(86400-i*14400)*1000);ctx.fillText(d.getHours().toString().padStart(2,'0')+':'+d.getMinutes().toString().padStart(2,'0'),x,h-8);}ctx.textAlign='left';
  const xFor=p=>left+pw*(1-Math.min(86400,p[0])/86400),yFor=p=>top+ph*(hi-p[1])/range;
  let segments=[],segment=[];for(const p of points){if(p[1]===null){if(segment.length)segments.push(segment);segment=[];}else segment.push(p);}if(segment.length)segments.push(segment);
  for(const group of segments){if(group.length>1){const fill=ctx.createLinearGradient(0,top,0,top+ph);fill.addColorStop(0,dark?'#b7ceff28':'#507dff24');fill.addColorStop(1,dark?'#b7ceff05':'#507dff05');ctx.beginPath();group.forEach((p,i)=>i?ctx.lineTo(xFor(p),yFor(p)):ctx.moveTo(xFor(p),yFor(p)));ctx.lineTo(xFor(group[group.length-1]),top+ph);ctx.lineTo(xFor(group[0]),top+ph);ctx.closePath();ctx.fillStyle=fill;ctx.fill();}ctx.beginPath();group.forEach((p,i)=>i?ctx.lineTo(xFor(p),yFor(p)):ctx.moveTo(xFor(p),yFor(p)));ctx.strokeStyle=blue;ctx.lineWidth=2;ctx.stroke();}
  const selected=historySelected!==null?points[historySelected]:valid[valid.length-1];if(selected&&selected[1]!==null){const x=xFor(selected),y=yFor(selected);ctx.beginPath();ctx.arc(x,y,4.5,0,Math.PI*2);ctx.fillStyle=dark?'#27364e':'#fff';ctx.fill();ctx.strokeStyle=blue;ctx.lineWidth=2;ctx.stroke();if(id==='historyCanvas'){const node=el('chartTooltip');node.hidden=false;node.textContent=selected[1].toFixed(1)+' °C';node.style.left=Math.max(left,Math.min(w-68,x-27))+'px';node.style.right='auto';node.style.top=Math.max(0,y-33)+'px';}}
  else if(id==='historyCanvas')el('chartTooltip').hidden=true;
  if(!valid.length){ctx.fillStyle=muted;ctx.textAlign='center';ctx.fillText(uiLanguage==='en'?'Collecting real readings…':'正在积累真实温度记录…',left+pw/2,top+ph*.57);ctx.textAlign='left';}
}
function drawCharts(){if(!browserUI)return;const msg=historyMessage();el('historyNotice').textContent=msg;el('expandedHistoryNotice').textContent=msg;if(activeTab==='home')drawChart('historyCanvas');if(!el('chartShade').hidden)drawChart('expandedCanvas');}
function chartPointer(event,id){if(!historyData)return;const rect=el(id).getBoundingClientRect(),fraction=Math.max(0,Math.min(1,(event.clientX-rect.left-35)/(rect.width-45))),age=(1-fraction)*86400;let nearest=null,distance=Infinity;historyData.points.forEach((p,i)=>{if(p[1]!==null&&Math.abs(p[0]-age)<distance){nearest=i;distance=Math.abs(p[0]-age);}});historySelected=nearest;drawCharts();}
if(browserUI){
  for(const tab of ['home','settings','advanced'])el('nav'+tab[0].toUpperCase()+tab.slice(1)).addEventListener('click',()=>switchTab(tab));
  el('settingsBack').addEventListener('click',()=>switchTab('home'));el('advancedBack').addEventListener('click',()=>switchTab('home'));el('homeRule').addEventListener('click',()=>switchTab('settings'));
  for(const id of ['autoSwitch','settingsAutoSwitch'])el(id).addEventListener('click',()=>{const c=temperatureControl();if(c)quickMode(c.mode==='on'?'off':'on');});
  el('modeButton').addEventListener('click',()=>openChoices('mode'));
  for(const id of ['languageButton','languageSettings'])el(id).addEventListener('click',()=>openChoices('language'));
  el('themeSettings').addEventListener('click',()=>openChoices('theme'));el('themeButton').addEventListener('click',()=>setTheme(effectiveTheme()==='dark'?'light':'dark'));
  for(const [button,field]of Object.entries({editBoostC:'tcBoostC',editBoostMinutes:'tcBoostMinutes',editAlertC:'tcAlertC',editAlertMinutes:'tcAlertMinutes',editPressCount:'tcPressCount',editCooldown:'tcCooldownMinutes'}))el(button).addEventListener('click',()=>openEditor(field));
  el('editorDone').addEventListener('click',acceptEditor);for(const id of ['editorClose','editorCancel'])el(id).addEventListener('click',closeEditor);
  el('choiceClose').addEventListener('click',()=>{el('choiceShade').hidden=true;});
  el('autoInfo').addEventListener('click',()=>{el('helpShade').hidden=false;});el('helpClose').addEventListener('click',()=>{el('helpShade').hidden=true;});
  el('expandChart').addEventListener('click',()=>{el('chartShade').hidden=false;maybeReadHistory();drawCharts();});el('chartClose').addEventListener('click',()=>{el('chartShade').hidden=true;});
  el('dismissNotice').addEventListener('click',()=>{noticeDismissed=true;renderUi();});
  for(const id of ['historyCanvas','expandedCanvas']){el(id).addEventListener('pointerdown',e=>chartPointer(e,id));el(id).addEventListener('pointermove',e=>{if(e.buttons)chartPointer(e,id);});}
  document.addEventListener('keydown',e=>{
    if(e.key==='Escape'){closeEditor();for(const id of ['choiceShade','chartShade','helpShade'])el(id).hidden=true;}
    if(e.key==='Tab'){
      const open=['editorShade','choiceShade','chartShade','helpShade'].map(el).find(node=>!node.hidden);
      if(open){const choices=Array.from(open.querySelectorAll('button:not([disabled]),input:not([disabled]),select:not([disabled])'));if(choices.length){const first=choices[0],last=choices[choices.length-1];if(e.shiftKey&&document.activeElement===first){e.preventDefault();last.focus();}else if(!e.shiftKey&&document.activeElement===last){e.preventDefault();first.focus();}}}
    }
  });
  for(const id of ['editorShade','choiceShade','chartShade','helpShade'])el(id).addEventListener('click',e=>{if(e.target===el(id)){if(id==='editorShade')closeEditor();else el(id).hidden=true;}});
  window.addEventListener('resize',()=>{drawCharts();updateFooterSize();});
  if(typeof window.matchMedia==='function'){const media=window.matchMedia('(prefers-color-scheme: dark)');media.addEventListener?.('change',()=>{if(uiTheme==='system')setTheme('system');});}
  setLanguage(storageGet('vita-heater-language','bi'));setTheme(storageGet('vita-heater-theme','system'));switchTab('home');
}
readState();setInterval(readState,2000);setInterval(()=>{if(browserUI)maybeReadHistory();},60000);

</script></body></html>
)HTML";
