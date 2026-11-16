#pragma once

const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>暖气按钮附件</title><style>
*{box-sizing:border-box}body{margin:0;padding:24px 16px;background:#eef2f6;color:#172638;font:16px system-ui,-apple-system,sans-serif}main{max-width:480px;margin:auto;background:white;border-radius:20px;padding:24px}h1{font-size:26px;margin:0 0 20px}p{line-height:1.6}button,input{font:inherit;border-radius:11px;min-height:50px}button{border:0;padding:10px 14px;background:#e7edf6;color:#163d70;cursor:pointer}button:disabled{opacity:.45;cursor:default}.primary{width:100%;font-size:22px;background:#2254cd;color:white;margin:14px 0 10px}.cancel{width:100%;color:#9c2830;background:#ffebeb}.status{padding:14px;border-radius:12px;background:#edf3ff}.temperature{font-size:32px;font-variant-numeric:tabular-nums;margin:22px 0 0}.hint{font-size:14px;color:#526277}.bad{background:#fff0df;color:#783e0d}details{border-top:1px solid #dde3eb;margin-top:25px;padding-top:20px}summary{cursor:pointer;font-weight:600}.row{display:flex;gap:8px;margin:10px 0}.row>*{flex:1;min-width:0}input{width:100%;border:1px solid #8d9baa;padding:10px}label{display:block;margin-top:16px}.measure{font-size:14px;color:#526277;margin-top:5px}button:focus-visible,input:focus-visible,summary:focus-visible{outline:3px solid #172638;outline-offset:3px}
select{font:inherit;border-radius:11px;min-height:50px;width:100%;border:1px solid #8d9baa;padding:10px;background:white}select:focus-visible{outline:3px solid #172638;outline-offset:3px}
</style></head><body><main><h1>暖气按钮附件</h1>
<div id="status" class="status" role="status" aria-live="polite">正在连接，只读取状态…</div>
<p id="bootNotice" class="hint bad" role="status" hidden></p>
<p id="temperature" class="temperature">— ℃</p><p id="measure" class="measure">等待新测量</p>
<button id="warmest" class="primary" type="button" disabled>一键最暖 · 按4次</button>
<button id="press" class="primary" type="button" disabled>按一下</button>
<button id="cancel" class="cancel" type="button" disabled>取消并退回</button>
<p id="notice" class="hint" role="status">未校准时，正式按压不可用。</p>
<p id="cloud" class="hint">Blynk：正在检查</p>
<p class="hint">“流程完成”只表示摆臂动作结束，不证明暖气已到最暖档；实际档位请现场确认。四次流程一旦开始，关闭网页或断开 Wi-Fi 后仍由本机继续既定4次；“取消并退回”会终止余下次数并退回松开位。重复点击不排队、不重发。</p>
<details id="temperatureSettingsPanel" hidden><summary>温度提醒与低温补按</summary>
<p class="hint">关闭：不再发起自动补按；试运行：只显示计划，不驱动舵机；实际补按：达到条件后会按键。选择模式或修改参数都只是草稿，必须手动点击保存才生效。已开始的动作仍由“取消并退回”处理。低温提醒独立工作。</p>
<p class="hint">低温补按只能请求升档，不能主动降档，不是精确双向恒温。每批次数由你选择；两批最短间隔结束后，重新累计完整的连续低温时间，满足条件就再次补按。温度持续偏低也会按此规则重复，不需要先回升1℃。</p>
<p class="hint">“取消并退回”或Siri停止口令只取消本次动作；要持续停用自动补按，请把模式选为关闭并保存。</p>
<p class="hint">成功保存后会记住模式和参数，重启恢复最后保存的关闭、试运行或实际补按。实际补按重启时，无可用记录或时间无法确认，先保护10分钟；有有效记录时，按当前成功保存的两批补按间隔计算剩余等待。等待结束后再重新完整低温计时，不续做旧批次。选择关闭并成功保存后，重启也保持关闭。</p>
<p id="tcRuntimeStatus" class="status" role="status">等待读取温度设置…</p>
<p id="tcResumeStatus" class="hint" role="status" hidden></p>
<label for="tcAlertC">低温提醒阈值（5–30℃，精度0.1℃）</label><input id="tcAlertC" type="number" min="5" max="30" step="0.1" inputmode="decimal" disabled>
<label for="tcAlertMinutes">提醒需连续低温（1–60分钟）</label><input id="tcAlertMinutes" type="number" min="1" max="60" step="1" inputmode="numeric" disabled>
<label for="tcBoostC">补按阈值（5–30℃，精度0.1℃）</label><input id="tcBoostC" type="number" min="5" max="30" step="0.1" inputmode="decimal" disabled>
<label for="tcBoostMinutes">补按需连续低温（1–60分钟）</label><input id="tcBoostMinutes" type="number" min="1" max="60" step="1" inputmode="numeric" disabled>
<label for="tcPressCount">每批补按几次（试运行只记录计划）</label><select id="tcPressCount" disabled><option value="1">1次</option><option value="2">2次</option><option value="3">3次</option><option value="4">4次</option></select>
<label for="tcCooldownMinutes">两批补按最短间隔（10–180分钟）</label><input id="tcCooldownMinutes" type="number" min="10" max="180" step="1" inputmode="numeric" disabled>
<label for="tcMode">补按模式</label><select id="tcMode" disabled><option value="off">关闭 · 不补按</option><option value="preview">试运行 · 只显示计划</option><option id="tcModeOn" value="on" hidden disabled>实际补按 · 会按键</option></select>
<p id="tcAvailability" class="hint">正在读取实际补按是否可用…</p>
<button id="tcSave" type="button" disabled>保存温度设置</button><p id="tcSettingsNotice" class="hint" role="status">修改不会自动保存。</p>
</details>
<details><summary>安装位置校准</summary>
<p id="bootDetails" class="hint">上次启动原因：等待读取。</p>
<p class="hint">先确认摆臂周围安全。首次请手动输入你选择的当前位置刻度，再点“移动到此值”；程序不会猜测松开位或自动扫动。刻度为控制脉宽，不是实测角度。</p>
<label for="pulse">位置（1000–2000 μs）</label><input id="pulse" type="number" inputmode="numeric" min="1000" max="2000" step="1" placeholder="请手动输入" autocomplete="off" disabled>
<p class="hint">请输入 1000–2000 μs；原 09 刻度 n 换算为 1000 + 10 × n。只修改输入框不会移动，须再点“移动到此值”。</p>
<p id="inputHint" class="hint" role="status">尚未输入位置；请先填入你已确定可安全到达的值。</p>
<div class="row"><button id="minus" type="button" disabled>−5 μs</button><button id="jog" type="button" disabled>移动到此值</button><button id="plus" type="button" disabled>＋5 μs</button></div>
<p class="hint">每次微调只有 5 μs，肉眼可能不明显；先观察位置与控制脉宽，不要因此连续盲点或自行加大幅度。</p>
<p id="position" class="hint">控制信号尚未启动。</p>
<p id="leaseNotice" class="hint" role="status">校准每次手动调节后最多保持 15 秒；页面不会自动续期。</p>
<div class="row"><button id="markRelease" type="button" disabled>记录完全松开位</button><button id="markPress" type="button" disabled>记录刚好触发位</button></div>
<p id="calibration" class="hint">松开位：未记录；按压位：未记录</p>
<button id="save" type="button" disabled>保存这两个位置</button>
<p class="hint">每次只微调并观察，到位后再记录。请先记录完全松开位，再寻找刚好触发位。保存前点“取消并退回”：已有刚记录或保存的松开位时，取消或 15 秒无操作都会退回该位置；尚未记录任何松开位时，仅停止控制信号，不能保证机械松开。观察退回完成后再保存。换舵盘或支架后重新校准。</p>
</details><noscript><p>请启用 JavaScript 才能操作。</p></noscript></main><script>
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
async function action(op,pulse){
  const age=Date.now()-snapshotAt;
  if(!snapshot||!Number.isInteger(snapshot.now)||snapshot.now<0||snapshot.now>4294967295||age<0||age>=10000){
    message('状态已过期，正在重新读取；确认新状态后请再手动点击一次。',true);readState();return;
  }
  if(!available(op))return;
  let settings=null,preservedTemperatureDraft=null;
  if(op==='temperature_settings'){
    const checked=temperatureValues();if(checked.error){temperatureNotice(checked.error,true);return;}settings=checked.values;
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
readState();setInterval(readState,2000);
</script></body></html>)HTML";
