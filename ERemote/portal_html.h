/* portal_html.h -- ERemote main control portal (served when provisioned).
   Bilingual English / Arabic with RTL support; language choice persists in
   localStorage (key "erl", shared with the setup wizard page).
   Talks to the /api/* endpoints defined in ERemote.ino. */
#pragma once

const char PORTAL_HTML[] PROGMEM = R"PORTAL(
<!DOCTYPE html><html lang="ar" dir="rtl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ERemote</title><style>
:root{--b:#0f766e;--b2:#0ea5a4;--bg:#0b1220;--card:#131c2b;--line:#243244;
--txt:#f2f6fb;--mut:#b3c0d4;--ok:#86efac;--bad:#fca5a5;--warn:#fcd34d}
*{box-sizing:border-box}
body{margin:0;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Tahoma,sans-serif;
font-size:16px;background:var(--bg);color:var(--txt);min-height:100vh;padding:16px 16px 40px}
.wrap{max-width:440px;margin:0 auto}
header{display:flex;align-items:center;gap:12px;margin-bottom:16px}
.logo{width:40px;height:40px;border-radius:12px;flex:none;
background:linear-gradient(135deg,var(--b),var(--b2));display:grid;place-items:center}
.logo svg{width:22px;height:22px;color:#fff}
header h1{font-size:18px;margin:0;flex:1}
#clock{font-size:13px;color:var(--mut)}
.langs{display:flex;gap:4px}
.lang{padding:6px 10px;font-size:13px;font-weight:600;background:var(--line);
border:0;border-radius:10px;color:var(--txt);cursor:pointer;font-family:inherit}
.lang.on{background:var(--b);color:#fff}
html:lang(ko) body{word-break:keep-all;overflow-wrap:break-word}
section{background:var(--card);border:1px solid var(--line);border-radius:16px;
padding:16px;margin-bottom:14px}
h2{font-size:15px;margin:0 0 12px;color:var(--mut);font-weight:600;
text-transform:uppercase;letter-spacing:.04em}
.row{display:flex;align-items:center;justify-content:space-between;gap:10px;
padding:10px 0;border-top:1px solid var(--line)}
.row:first-of-type{border-top:0}
.bt{font-weight:700;font-size:17px}
.st{font-size:13.5px;color:var(--mut)}
.st.on{color:var(--ok)}
.acts{display:flex;gap:8px;flex:none}
button{border:0;border-radius:12px;padding:11px 17px;font-size:16px;font-weight:700;
color:#fff;background:var(--b);cursor:pointer;font-family:inherit}
button.sec{background:var(--line)}
button.danger{background:#7f1d1d;width:100%}
button:disabled{opacity:.5}
.msg{font-size:15px;color:var(--warn);margin-top:10px;display:none}
input,select{width:100%;padding:12px;margin-bottom:10px;border:1px solid var(--line);
border-radius:10px;background:var(--bg);color:var(--txt);font-size:16.5px;font-family:inherit}
label{display:block;font-size:13.5px;color:var(--mut);margin-bottom:4px}
.inline{display:flex;gap:8px}
.inline>*{flex:1}
.days{display:flex;gap:6px;margin-bottom:12px;flex-wrap:wrap}
.day{flex:1;min-width:38px;padding:9px 0;text-align:center;font-size:13.5px;font-weight:600;
border:1px solid var(--line);border-radius:9px;background:var(--bg);color:var(--mut);
cursor:pointer;user-select:none}
.day.sel{background:var(--b);border-color:var(--b);color:#fff}
.sched{display:flex;align-items:center;justify-content:space-between;gap:8px;
padding:10px 0;border-bottom:1px solid var(--line);font-size:16px}
.sched .del{background:none;color:var(--bad);font-size:18px;padding:2px 10px}
.sched .meta{color:var(--mut);font-size:13.5px}
.empty{color:var(--mut);font-size:15px;padding:6px 0}
.kv{display:flex;justify-content:space-between;font-size:15px;padding:4px 0}
.kv span:first-child{color:var(--mut)}
.radio{display:flex;align-items:center;gap:9px;margin-bottom:11px;font-size:16px}
.radio input{width:auto;margin:0}
.chk{display:flex;align-items:center;gap:9px;margin:8px 0 12px;font-size:14px;color:var(--txt)}
.chk input{width:auto;margin:0;transform:scale(1.2)}
.desc{font-size:15px;color:var(--mut);margin:0 0 10px;line-height:1.5}
.linkrow{display:flex;gap:8px}
.linkrow input{direction:ltr;text-align:left;font-size:14px;margin-bottom:0}
.linkrow button{flex:none}
.led{width:14px;height:14px;border-radius:50%;background:#4b5563;flex:none;
display:inline-block;transition:background .3s,box-shadow .3s}
.led.on{background:#22c55e;box-shadow:0 0 12px rgba(34,197,94,.85);
animation:ledpulse 1.6s ease-in-out infinite}
@keyframes ledpulse{50%{box-shadow:0 0 4px rgba(34,197,94,.35)}}
#toast{position:fixed;bottom:18px;left:50%;transform:translateX(-50%);
background:#1e293b;border:1px solid var(--line);color:var(--txt);padding:11px 18px;
border-radius:12px;font-size:15px;display:none;max-width:90vw;box-shadow:0 8px 24px rgba(0,0,0,.5)}
.hbtn{display:inline-grid;place-items:center;width:20px;height:20px;border-radius:50%;
background:var(--line);color:var(--mut);font-size:12px;font-weight:800;border:0;cursor:pointer;
padding:0;flex:none;margin-inline-start:2px;font-family:inherit;vertical-align:middle}
.modalbg{display:none;position:fixed;inset:0;background:rgba(0,0,0,.55);z-index:50;
align-items:center;justify-content:center;padding:20px}
.modalbg.show{display:flex}
.modal{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:20px;
max-width:380px;width:100%;max-height:80vh;overflow:auto;position:relative;
box-shadow:0 20px 50px rgba(0,0,0,.5)}
.mclose{position:absolute;top:10px;inset-inline-end:10px;background:var(--line);color:var(--txt);
border:0;border-radius:50%;width:30px;height:30px;font-size:18px;line-height:1;padding:0;cursor:pointer}
.modal h3{margin:0 30px 10px 0;font-size:17px}
.helpbody{color:var(--mut);font-size:14.5px;line-height:1.7;white-space:pre-line}
</style></head><body><div class="wrap">

<header>
  <div class="logo"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"
  stroke-linecap="round"><path d="M4 6h16v9H4z"/><path d="M8 19h8M12 15v4"/>
  <circle cx="8" cy="10.5" r="1"/><path d="M12 9v3M16 9v3"/></svg></div>
  <h1>ERemote <div id="clock"></div></h1>
  <div class="langs" id="langs"><button class="lang" data-l="ar" onclick="setLang('ar')">عربي</button><button class="lang" data-l="en" onclick="setLang('en')">EN</button><button class="lang" data-l="ko" onclick="setLang('ko')">한국어</button></div>
</header>

<section>
  <h2><span data-k="remote"></span><button class="hbtn" onclick="showHelp('remote')">?</button></h2>
  <div class="row"><div><div class="bt" data-k="on"></div><div class="st" id="st_on"></div></div>
    <div class="acts"><button onclick="doSend('on')" data-k="send"></button>
    <button class="sec" onclick="doRec('on')" data-k="rec"></button></div></div>
  <div class="row"><div><div class="bt" data-k="off"></div><div class="st" id="st_off"></div></div>
    <div class="acts"><button onclick="doSend('off')" data-k="send"></button>
    <button class="sec" onclick="doRec('off')" data-k="rec"></button></div></div>
  <div class="row"><div><div class="bt" data-k="eco"></div><div class="st" id="st_eco"></div></div>
    <div class="acts"><button onclick="doSend('eco')" data-k="send"></button>
    <button class="sec" onclick="doRec('eco')" data-k="rec"></button></div></div>
  <div class="msg" id="recmsg"></div>
</section>

<section>
  <h2 style="display:flex;align-items:center;gap:9px"><span class="led" id="rled"></span>
  <span data-k="rTitle"></span><button class="hbtn" onclick="showHelp('access')">?</button></h2>
  <p class="desc" data-k="rDesc"></p>
  <div class="kv"><span data-k="status"></span><span id="rst">-</span></div>
  <div id="rlinkbox" style="display:none;margin-top:8px">
    <label data-k="rLink"></label>
    <div class="linkrow"><input id="rlink" readonly>
    <button class="sec" onclick="copyLink()" data-k="copy"></button></div>
    <p id="rwarn" data-k="rWarn" style="color:var(--bad);font-weight:700;font-size:14px;
    line-height:1.6;margin:8px 0 0"></p>
  </div>
  <p class="desc" id="rwait" data-k="rWait" style="display:none;margin:8px 0 0"></p>
  <p class="desc" id="rerr" style="display:none;margin:6px 0 0;color:var(--warn)"></p>
  <div style="margin-top:10px;padding-top:10px;border-top:1px solid var(--line)">
    <div class="kv"><span data-k="pinStatus"></span><span id="pinst">-</span></div>
    <button class="sec" style="width:100%;margin-top:8px" onclick="togglePinForm()" data-k="pinChange"></button>
    <div id="pinform" style="display:none;margin-top:10px">
      <label data-k="pinNew"></label>
      <input id="pin_new" type="tel" maxlength="4" inputmode="numeric" placeholder="0000">
      <div class="inline">
        <button onclick="savePin()" data-k="save"></button>
        <button class="sec" onclick="removePin()" data-k="pinRemove"></button>
      </div>
    </div>
  </div>
</section>

<section>
  <h2 style="display:flex;align-items:center;gap:9px"><span class="led" id="gled"></span>
  <span data-k="genset"></span><button class="hbtn" onclick="showHelp('genset')">?</button></h2>
  <p class="desc" data-k="gsDesc"></p>
  <div class="kv"><span data-k="status"></span><span id="gdet">-</span></div>
  <div style="margin-top:8px">
    <label data-k="gsOnHdr" style="font-weight:700;color:var(--txt);margin-bottom:6px"></label>
    <div class="radio"><input type="radio" name="gs" id="gs_dis" value="disabled" checked>
      <label for="gs_dis" style="margin:0" data-k="gsDis"></label></div>
    <div class="radio"><input type="radio" name="gs" id="gs_off" value="off">
      <label for="gs_off" style="margin:0" data-k="gsOff"></label></div>
    <div class="radio"><input type="radio" name="gs" id="gs_eco" value="eco">
      <label for="gs_eco" style="margin:0" data-k="gsEco"></label></div>
    <label data-k="gsOffHdr" style="font-weight:700;color:var(--txt);margin:10px 0 6px"></label>
    <div class="radio"><input type="radio" name="gso" id="gso_dis" value="disabled" checked>
      <label for="gso_dis" style="margin:0" data-k="gsDis"></label></div>
    <div class="radio"><input type="radio" name="gso" id="gso_on" value="on">
      <label for="gso_on" style="margin:0" data-k="gsOn"></label></div>
    <div class="radio"><input type="radio" name="gso" id="gso_off" value="off">
      <label for="gso_off" style="margin:0" data-k="gsOff"></label></div>
    <div class="radio"><input type="radio" name="gso" id="gso_eco" value="eco">
      <label for="gso_eco" style="margin:0" data-k="gsEco"></label></div>
    <label data-k="gsDelay"></label>
    <input id="g_delay" type="number" min="0" max="3600" value="3" inputmode="numeric">
    <label class="chk"><input type="checkbox" id="g_ecoon"><span data-k="ecoOn"></span></label>
    <label data-k="gsSsid"></label>
    <input id="g_ssid" maxlength="32" value="GENSET_ACTIVE">
    <button style="width:100%" onclick="gsSave()" data-k="save"></button>
  </div>
</section>

<section>
  <h2><span data-k="schedules"></span><button class="hbtn" onclick="showHelp('sched')">?</button></h2>
  <div id="slist"></div>
  <div style="margin-top:12px">
    <div class="inline">
      <div><label data-k="action"></label>
        <select id="s_act"><option value="on" data-k="on"></option>
        <option value="off" data-k="off"></option>
        <option value="eco" data-k="eco"></option></select></div>
      <div><label data-k="at"></label><input id="s_time" type="time" value="14:00"></div>
    </div>
    <label data-k="days"></label>
    <div class="days" id="s_days"></div>
    <button style="width:100%" onclick="addSched()" data-k="add"></button>
  </div>
</section>

<section>
  <h2><span data-k="wifi"></span><button class="hbtn" onclick="showHelp('wifi')">?</button></h2>
  <div class="kv"><span data-k="status"></span><span id="wst"></span></div>
  <div class="kv"><span>IP</span><span id="wip">-</span></div>
  <div style="margin-top:8px">
    <label data-k="ssid"></label>
    <div class="linkrow"><select id="w_sel" onchange="wSel()"></select>
    <button class="sec" onclick="wScan(1)" data-k="rescan"></button></div>
    <input id="w_ssid" maxlength="32" style="display:none">
    <label data-k="pass"></label><input id="w_pass" type="password" maxlength="64">
    <div class="inline">
      <button onclick="wifiSave()" data-k="save"></button>
      <button class="sec" onclick="wifiForget()" data-k="forget"></button>
    </div>
  </div>
</section>

<section>
  <h2><span data-k="time"></span><button class="hbtn" onclick="showHelp('time')">?</button></h2>
  <div class="kv"><span data-k="devtime"></span><span id="now">-</span></div>
  <div style="margin-top:8px">
    <div class="radio"><input type="radio" name="tm" id="tm_ntp" checked
      onchange="manualBox()"><label for="tm_ntp" style="margin:0" data-k="ntp"></label></div>
    <div class="radio"><input type="radio" name="tm" id="tm_man"
      onchange="manualBox()"><label for="tm_man" style="margin:0" data-k="manual"></label></div>
    <div id="manbox" style="display:none"><input id="t_iso" type="datetime-local"></div>
    <label data-k="tz"></label>
    <select id="t_tz">
      <option value="Asia/Baghdad" data-k="baghdad"></option>
      <option value="Asia/Dubai" data-k="dubai"></option>
      <option value="Asia/Seoul" data-k="seoul"></option>
    </select>
    <button style="width:100%" onclick="timeSave()" data-k="apply"></button>
  </div>
</section>

<section>
  <h2><span data-k="advanced"></span><button class="hbtn" onclick="showHelp('adv')">?</button></h2>
  <label class="chk" style="margin-bottom:12px"><input type="checkbox" id="ledon" onchange="ledSave()"><span data-k="ledOn"></span></label>
  <button class="sec" style="width:100%;margin-bottom:10px"
    onclick="location.href='/?setup=1'" data-k="wizBtn"></button>
  <button class="danger" onclick="factory()" data-k="factory"></button>
</section>

</div>
<div class="modalbg" id="helpbg" onclick="if(event.target===this)closeHelp()">
  <div class="modal">
    <button class="mclose" onclick="closeHelp()">×</button>
    <h3 id="helpT"></h3>
    <div id="helpB" class="helpbody"></div>
  </div>
</div>
<div id="toast"></div><script>
var D={
en:{remote:'Remote',on:'Turn ON',off:'Turn OFF',eco:'ECO mode',send:'Send',rec:'Record',
recorded:'Recorded',empty:'Not recorded',noCode:'Record this button first.',
recording:'Point the AC remote at the device and press its button now…',
recOk:'Code recorded!',recFail:'Nothing received — try again.',
recOvf:'Signal too long for the buffer — try again from ~30 cm away.',
queued:'Command sent.',
schedules:'Schedules',action:'Action',at:'Time',days:'Days',add:'Add schedule',
none:'No schedules yet.',pickDay:'Pick at least one day.',schedFull:'You can have up to 20 schedules.',
rTitle:'Remote access',
rDesc:'Control this AC from anywhere over the internet using your personal link.',
rLink:'Your personal link',copy:'Copy',copied:'Link copied.',
rWarn:'⚠ Save this link! The ERemote Wi-Fi turns off a few minutes after setup to rest the device; afterwards you reach the AC through this link.',
pinStatus:'Link PIN',pinOn:'Protected',pinOff:'Not set',pinChange:'Set / change PIN',
pinNew:'New 4-digit PIN (leave blank and press Remove to clear it)',pinRemove:'Remove PIN',
rOn:'Connected to server',rOff:'Not connected',
rWait:'Waiting for internet connection to set up remote access…',
rErrNet:'Cannot reach the server — check the server address, that it is running, and that port 80 is open.',
rErr403:'The server refused this device (identity conflict) — an old registration for this chip must be deleted on the server.',
rErrHttp:'Server error (HTTP ',
genset:'AutoGenset',
gsDesc:"When the generator's Wi-Fi network appears (neighborhood genset switched on), the device automatically sends a command to the AC.",
gsDis:'Disabled',gsOn:'Turn AC ON',gsOff:'Turn AC OFF',gsEco:'Switch to ECO',
gsOnHdr:'When the generator turns ON:',gsOffHdr:'When the generator turns OFF:',
ecoOn:'ECO: turn the AC on first, then switch to ECO (needed on most units)',
gsDelay:'Delay before sending (seconds)',gsSsid:'Generator network name',
gsDet:'Generator detected',gsNo:'Not detected',
delayS:['3 seconds','5 seconds','10 seconds','15 seconds','30 seconds','1 minute','2 minutes','5 minutes'],
wifi:'Wi-Fi',status:'Status',conn:'Connected',noconn:'Not connected',
ssid:'Wi-Fi name',pass:'Password',save:'Save',forget:'Forget network',
rescan:'Refresh',otherNet:'Other network…',wizBtn:'Run setup wizard',
ledOn:'Blink the LED when an IR command is sent',
time:'Time & clock',devtime:'Device time',ntp:'Automatic (internet time)',
manual:'Set manually',tz:'Time zone',apply:'Apply',
baghdad:'Baghdad / Kuwait / Riyadh (GMT+3)',dubai:'Dubai (GMT+4)',seoul:'Seoul / Tokyo (GMT+9)',
advanced:'Advanced',factory:'Factory reset',
factoryMsg:'Erase EVERYTHING (codes, Wi-Fi, schedules)?',
saved:'Saved.',err:'Error — try again.',lang:'عربي',
dayS:['Sun','Mon','Tue','Wed','Thu','Fri','Sat'],
actS:{on:'ON',off:'OFF',eco:'ECO'},
h_remoteT:'Remote control',
h_remote:'Send replays the recorded signal to the AC right now.\n\nRecord captures a button from your AC’s own remote — point it at the black dot on the device and press the button within 30 seconds. Recording again overwrites the old code for that button.',
h_accessT:'Remote access',
h_access:'Once online, this device gets a personal link (er.my.to/r/CODE) that works from anywhere, not just your home Wi-Fi.\n\nAnyone with the link — and its PIN, if you set one — can control this AC, so treat the link like a password.\n\nIf you ever share the code by mistake, set or change the PIN below. Even a factory reset keeps this device’s code the same on purpose (so your link never breaks), so the PIN is the real fix for an accidentally-shared code.',
h_gensetT:'AutoGenset',
h_genset:'Watches for the Wi-Fi network broadcast by a small GENSET_ACTIVE emitter at your neighborhood generator.\n\n“When the generator turns ON” fires after the delay once that network appears — ECO saves the generator’s amps, OFF turns the AC off entirely.\n“When the generator turns OFF” fires once the network disappears — handy for turning the AC back ON automatically when grid power returns.\n\nThe ECO checkbox sends ON first, then ECO a moment later, because on most remotes the ECO button only works while the unit is already running.',
h_schedT:'Schedules',
h_sched:'Runs ON, OFF, or ECO automatically at a chosen time on the days you pick. Add up to 20; tap × next to one to remove it.',
h_wifiT:'Wi-Fi',
h_wifi:'The home network this device joins for internet access — needed for the clock and the remote link. Pick a network from the list, or choose “Other network…” to type a hidden network’s name yourself. “Forget network” disconnects and clears the saved password.',
h_timeT:'Time & clock',
h_time:'Automatic uses internet time and needs Wi-Fi. Set manually lets you type the date and time yourself if there’s no internet. The time zone affects exactly when schedules fire.',
h_advT:'Advanced',
h_adv:'The LED option blinks the device’s built-in light for about a second every time it sends an IR command, as a visual confirmation.\n\n“Run setup wizard” re-opens the guided step-by-step setup at any time.\n\nFactory reset erases everything on this device — recorded buttons, Wi-Fi, schedules, and settings — and restarts the wizard. It does NOT change this device’s permanent code or link.'},
ar:{remote:'التحكم',on:'تشغيل',off:'إطفاء',eco:'الوضع الاقتصادي',send:'إرسال',rec:'تسجيل',
recorded:'مسجَّل',empty:'غير مسجَّل',noCode:'سجِّل هذا الزر أولاً.',
recording:'وجِّه ريموت المكيف نحو الجهاز واضغط الزر الآن…',
recOk:'تم تسجيل الكود!',recFail:'لم يصل شيء — حاول مجدداً.',
recOvf:'الإشارة أطول من الذاكرة — حاول من مسافة ٣٠ سم تقريباً.',
queued:'تم إرسال الأمر.',
schedules:'الجدولة',action:'الإجراء',at:'الوقت',days:'الأيام',add:'إضافة جدولة',
none:'لا توجد جدولات بعد.',pickDay:'اختر يوماً واحداً على الأقل.',schedFull:'الحد الأقصى ٢٠ جدولة.',
rTitle:'التحكم عن بُعد',
rDesc:'تحكم بهذا المكيف من أي مكان عبر الإنترنت باستخدام رابطك الخاص.',
rLink:'رابطك الخاص',copy:'نسخ',copied:'تم نسخ الرابط.',
rWarn:'⚠ احفظ هذا الرابط! تنطفئ شبكة ERemote بعد دقائق من الإعداد لإراحة الجهاز؛ بعدها تصل للمكيف عبر هذا الرابط.',
pinStatus:'رمز حماية الرابط',pinOn:'محمي',pinOff:'غير مفعَّل',pinChange:'تعيين / تغيير الرمز',
pinNew:'رمز جديد من ٤ أرقام (اتركه فارغاً واضغط إزالة لحذفه)',pinRemove:'إزالة الرمز',
rOn:'متصل بالخادم',rOff:'غير متصل',
rWait:'بانتظار الاتصال بالإنترنت لإعداد التحكم عن بُعد…',
rErrNet:'تعذّر الوصول للخادم — تحقق من عنوان الخادم وأنه يعمل وأن المنفذ 80 مفتوح.',
rErr403:'رفض الخادم هذا الجهاز (تعارض هوية) — يجب حذف التسجيل القديم لهذه الشريحة من الخادم.',
rErrHttp:'خطأ من الخادم (HTTP ',
genset:'كشف المولّدة تلقائياً',
gsDesc:'عند ظهور شبكة واي فاي المولّدة (تشغيل مولّدة الحي)، يرسل الجهاز أمراً للمكيف تلقائياً.',
gsDis:'معطَّل',gsOn:'تشغيل المكيف',gsOff:'إطفاء المكيف',gsEco:'التحويل للوضع الاقتصادي',
gsOnHdr:'عند تشغيل المولّدة:',gsOffHdr:'عند إطفاء المولّدة:',
ecoOn:'الوضع الاقتصادي: شغّل المكيف أولاً ثم حوّله للاقتصادي (لازم لأغلب المكيفات)',
gsDelay:'التأخير قبل الإرسال (بالثواني)',gsSsid:'اسم شبكة المولّدة',
gsDet:'تم كشف المولّدة',gsNo:'غير مكشوفة',
delayS:['٣ ثوانٍ','٥ ثوانٍ','١٠ ثوانٍ','١٥ ثانية','٣٠ ثانية','دقيقة واحدة','دقيقتان','٥ دقائق'],
wifi:'الواي فاي',status:'الحالة',conn:'متصل',noconn:'غير متصل',
ssid:'اسم شبكة الواي فاي',pass:'كلمة المرور',save:'حفظ',forget:'نسيان الشبكة',
rescan:'تحديث',otherNet:'شبكة أخرى…',wizBtn:'إعادة تشغيل معالج الإعداد',
ledOn:'وميض المؤشر الضوئي عند إرسال أمر',
time:'الوقت والساعة',devtime:'وقت الجهاز',ntp:'تلقائي (وقت الإنترنت)',
manual:'ضبط يدوي',tz:'المنطقة الزمنية',apply:'تطبيق',
baghdad:'بغداد / الكويت / الرياض (+3)',dubai:'دبي (+4)',seoul:'سيول / طوكيو (+9)',
advanced:'متقدم',factory:'إعادة ضبط المصنع',
factoryMsg:'مسح كل شيء (الأكواد، الواي فاي، الجدولة)؟',
saved:'تم الحفظ.',err:'خطأ — حاول مجدداً.',lang:'EN',
dayS:['أحد','إثن','ثلا','أرب','خمي','جمع','سبت'],
actS:{on:'تشغيل',off:'إطفاء',eco:'اقتصادي'},
h_remoteT:'التحكم عن بُعد',
h_remote:'إرسال يعيد إرسال الإشارة المسجَّلة للمكيف فوراً.\n\nتسجيل يلتقط زراً من ريموت المكيف نفسه — وجّهه نحو النقطة السوداء على الجهاز واضغط الزر خلال ٣٠ ثانية. إعادة التسجيل تستبدل الكود القديم لذلك الزر.',
h_accessT:'التحكم عن بُعد',
h_access:'بمجرد اتصال الجهاز بالإنترنت، يحصل على رابط خاص (er.my.to/r/CODE) يعمل من أي مكان، وليس فقط ضمن واي فاي منزلك.\n\nأي شخص يملك الرابط — ورمز PIN إن قمت بتعيينه — يستطيع التحكم بالمكيف، لذا تعامل مع الرابط كأنه كلمة مرور.\n\nإذا شاركت الرمز بالخطأ مع أحد، عيّن أو غيّر رمز PIN أدناه. حتى إعادة ضبط المصنع تُبقي رمز هذا الجهاز كما هو عمداً (ليبقى رابطك صالحاً دائماً)، لذا رمز PIN هو الحل الحقيقي لمشاركة الرمز بالخطأ.',
h_gensetT:'كشف المولّدة تلقائياً',
h_genset:'يراقب شبكة الواي فاي التي يبثّها جهاز صغير باسم GENSET_ACTIVE عند مولّدة الحي.\n\n"عند تشغيل المولّدة" يُنفَّذ بعد التأخير المحدد فور ظهور تلك الشبكة — الاقتصادي يوفّر أمبيرات المولّدة، والإطفاء يطفئ المكيف بالكامل.\n"عند إطفاء المولّدة" يُنفَّذ فور اختفاء الشبكة — مفيد لتشغيل المكيف تلقائياً عند عودة كهرباء الشبكة العامة.\n\nخيار الاقتصادي يرسل التشغيل أولاً ثم الاقتصادي بعد لحظة، لأن زر الاقتصادي في أغلب الريموتات يعمل فقط والمكيف يعمل بالفعل.',
h_schedT:'الجدولة',
h_sched:'ينفّذ تشغيل أو إطفاء أو اقتصادي تلقائياً في وقت محدد وفي الأيام التي تختارها. أضف حتى ٢٠ جدولة؛ اضغط × بجانب أي جدولة لحذفها.',
h_wifiT:'الواي فاي',
h_wifi:'شبكة المنزل التي ينضم إليها الجهاز للوصول للإنترنت — لازمة للساعة وللرابط عن بُعد. اختر شبكة من القائمة، أو اختر "شبكة أخرى…" لكتابة اسم شبكة مخفية بنفسك. "نسيان الشبكة" يقطع الاتصال ويمسح كلمة المرور المحفوظة.',
h_timeT:'الوقت والساعة',
h_time:'تلقائي يستخدم وقت الإنترنت ويحتاج واي فاي. ضبط يدوي يتيح لك كتابة التاريخ والوقت بنفسك إن لم يوجد إنترنت. المنطقة الزمنية تحدد التوقيت الدقيق لتنفيذ الجدولات.',
h_advT:'متقدم',
h_adv:'خيار المؤشر الضوئي يجعل الضوء المدمج في الجهاز يومض لثانية تقريباً عند كل إرسال لأمر IR، كتأكيد بصري.\n\n"إعادة تشغيل معالج الإعداد" يفتح معالج الإعداد التدريجي من جديد في أي وقت.\n\nإعادة ضبط المصنع تمسح كل شيء في الجهاز — الأزرار المسجّلة، الواي فاي، الجدولة، والإعدادات — وتعيد تشغيل المعالج. هذا لا يغيّر رمز/رابط هذا الجهاز الدائم.'},
ko:{remote:'리모컨',on:'켜기',off:'끄기',eco:'ECO 모드',send:'보내기',rec:'등록',
recorded:'등록됨',empty:'등록 안 됨',noCode:'먼저 이 버튼을 등록하세요.',
recording:'에어컨 리모컨을 기기에 향하고 지금 버튼을 누르세요…',
recOk:'코드를 등록했어요!',recFail:'신호를 받지 못했어요 — 다시 시도하세요.',
recOvf:'신호가 버퍼보다 길어요 — 30cm 정도 떨어져서 다시 시도하세요.',
queued:'명령을 보냈어요.',
schedules:'예약',action:'동작',at:'시간',days:'요일',add:'예약 추가',
none:'등록된 예약이 없어요.',pickDay:'요일을 하나 이상 선택하세요.',schedFull:'예약은 최대 20개까지 등록할 수 있어요.',
rTitle:'원격 접속',
rDesc:'나만의 링크로 인터넷을 통해 어디서든 이 에어컨을 제어하세요.',
rLink:'나만의 링크',copy:'복사',copied:'링크를 복사했어요.',
rWarn:'⚠ 이 링크를 꼭 저장하세요! 기기를 쉬게 하려고 설정이 끝나면 몇 분 뒤 ERemote Wi-Fi가 꺼지고, 그 후에는 이 링크로 에어컨에 접속해요.',
pinStatus:'링크 PIN',pinOn:'보호됨',pinOff:'설정 안 됨',pinChange:'PIN 설정 / 변경',
pinNew:'새 4자리 PIN (비워 두고 “PIN 삭제”를 누르면 해제돼요)',pinRemove:'PIN 삭제',
rOn:'서버에 연결됨',rOff:'연결 안 됨',
rWait:'원격 접속을 설정하려고 인터넷 연결을 기다리는 중…',
rErrNet:'서버에 접속할 수 없어요 — 서버 주소와 실행 여부, 80번 포트가 열려 있는지 확인하세요.',
rErr403:'서버가 이 기기를 거부했어요 (신원 충돌) — 이 칩의 이전 등록을 서버에서 삭제해야 해요.',
rErrHttp:'서버 오류 (HTTP ',
genset:'AutoGenset',
gsDesc:'발전기(동네 발전기)의 Wi-Fi 네트워크가 나타나면 기기가 자동으로 에어컨에 명령을 보내요.',
gsDis:'사용 안 함',gsOn:'에어컨 켜기',gsOff:'에어컨 끄기',gsEco:'ECO로 전환',
gsOnHdr:'발전기가 켜질 때:',gsOffHdr:'발전기가 꺼질 때:',
ecoOn:'ECO: 에어컨을 먼저 켠 다음 ECO로 전환 (대부분의 기종에서 필요)',
gsDelay:'전송 전 대기 시간 (초)',gsSsid:'발전기 네트워크 이름',
gsDet:'발전기 감지됨',gsNo:'감지 안 됨',
delayS:['3초','5초','10초','15초','30초','1분','2분','5분'],
wifi:'Wi-Fi',status:'상태',conn:'연결됨',noconn:'연결 안 됨',
ssid:'Wi-Fi 이름',pass:'비밀번호',save:'저장',forget:'네트워크 삭제',
rescan:'새로고침',otherNet:'다른 네트워크…',wizBtn:'설정 마법사 실행',
ledOn:'IR 명령을 보낼 때 LED 깜빡이기',
time:'시간 & 시계',devtime:'기기 시간',ntp:'자동 (인터넷 시간)',
manual:'직접 설정',tz:'시간대',apply:'적용',
baghdad:'바그다드 / 쿠웨이트 / 리야드 (GMT+3)',dubai:'두바이 (GMT+4)',seoul:'서울 / 도쿄 (GMT+9)',
advanced:'고급',factory:'공장 초기화',
factoryMsg:'코드, Wi-Fi, 예약 등 모든 것을 지울까요?',
saved:'저장했어요.',err:'오류 — 다시 시도하세요.',lang:'한국어',
dayS:['일','월','화','수','목','금','토'],
actS:{on:'켜기',off:'끄기',eco:'ECO'},
h_remoteT:'리모컨',
h_remote:'“보내기”는 등록된 신호를 지금 바로 에어컨에 다시 보내요.\n\n“등록”은 에어컨 리모컨의 버튼 신호를 읽어 와요 — 기기의 검은 점에 리모컨을 향하고 30초 안에 버튼을 누르세요. 다시 등록하면 그 버튼의 이전 코드를 덮어써요.',
h_accessT:'원격 접속',
h_access:'인터넷에 연결되면 이 기기는 집 Wi-Fi뿐 아니라 어디서든 쓸 수 있는 나만의 링크(er.my.to/r/CODE)를 받아요.\n\n링크(PIN을 설정했다면 PIN도)를 아는 사람은 누구나 이 에어컨을 제어할 수 있으니, 링크를 비밀번호처럼 다루세요.\n\n코드를 실수로 공유했다면 아래에서 PIN을 설정하거나 바꾸세요. 공장 초기화를 해도 기기 코드는 일부러 그대로 유지돼요(링크가 끊기지 않도록). 그래서 실수로 공유한 코드에는 PIN이 진짜 해결책이에요.',
h_gensetT:'AutoGenset',
h_genset:'동네 발전기에 설치한 작은 GENSET_ACTIVE 송출기가 내보내는 Wi-Fi 네트워크를 감시해요.\n\n“발전기가 켜질 때”는 그 네트워크가 나타난 뒤 설정한 대기 시간이 지나면 실행돼요 — ECO는 발전기 전류를 아끼고, OFF는 에어컨을 완전히 꺼요.\n“발전기가 꺼질 때”는 네트워크가 사라지면 실행돼요 — 정전 후 전기가 다시 들어왔을 때 에어컨을 자동으로 켜기에 좋아요.\n\nECO 체크박스를 켜면 먼저 ON을 보내고 잠시 뒤 ECO를 보내요. 대부분의 리모컨에서 ECO 버튼은 에어컨이 이미 켜져 있을 때만 작동하기 때문이에요.',
h_schedT:'예약',
h_sched:'선택한 요일의 정해진 시간에 ON, OFF 또는 ECO를 자동으로 실행해요. 최대 20개까지 추가할 수 있고, 항목 옆의 ×를 누르면 삭제돼요.',
h_wifiT:'Wi-Fi',
h_wifi:'이 기기가 인터넷에 접속하기 위해 연결하는 집 네트워크예요 — 시계와 원격 링크에 필요해요. 목록에서 네트워크를 고르거나, “다른 네트워크…”를 선택해 숨겨진 네트워크의 이름을 직접 입력하세요. “네트워크 삭제”는 연결을 끊고 저장된 비밀번호를 지워요.',
h_timeT:'시간 & 시계',
h_time:'“자동”은 인터넷 시간을 쓰므로 Wi-Fi가 필요해요. “직접 설정”은 인터넷이 없을 때 날짜와 시간을 직접 입력할 수 있어요. 시간대는 예약이 실행되는 정확한 시각에 영향을 줘요.',
h_advT:'고급',
h_adv:'LED 옵션을 켜면 IR 명령을 보낼 때마다 기기 내장 LED가 약 1초간 깜빡여서 눈으로 확인할 수 있어요.\n\n“설정 마법사 실행”은 단계별 안내 설정을 언제든 다시 열어 줘요.\n\n공장 초기화는 등록한 버튼, Wi-Fi, 예약, 설정 등 이 기기의 모든 것을 지우고 마법사를 다시 시작해요. 기기의 고유 코드와 링크는 바뀌지 않아요.'}};
var L='ar',ST=null,selDays=[];
var DELAYS=[3,5,10,15,30,60,120,300];   // seconds; labels come from delayS

function t(k){return D[L][k]}
function $(id){return document.getElementById(id)}
function toast(m){var e=$('toast');e.textContent=m;e.style.display='block';
clearTimeout(e._t);e._t=setTimeout(function(){e.style.display='none'},3500)}

function showHelp(k){$('helpT').textContent=t('h_'+k+'T');$('helpB').textContent=t('h_'+k);
$('helpbg').classList.add('show')}
function closeHelp(){$('helpbg').classList.remove('show')}
document.addEventListener('keydown',function(e){if(e.key==='Escape')closeHelp()});

function markLang(l){var b=$('langs').children;for(var i=0;i<b.length;i++)b[i].className='lang'+(b[i].getAttribute('data-l')==l?' on':'')}
function loc(){return L=='ar'?'ar':L=='ko'?'ko-KR':'en-GB'}
function setLang(l){L=l;try{localStorage.setItem('erl',l)}catch(e){}
document.documentElement.lang=l;document.documentElement.dir=(l=='ar')?'rtl':'ltr';
var els=document.querySelectorAll('[data-k]');
for(var i=0;i<els.length;i++)els[i].textContent=t(els[i].getAttribute('data-k'));
markLang(l);
var so=$('w_sel');
if(so)for(var i=0;i<so.options.length;i++)
if(so.options[i].value=='__other')so.options[i].textContent=t('otherNet');
renderDays();render()}

function renderDays(){var b=$('s_days');b.innerHTML='';
for(var i=0;i<7;i++)(function(i){var d=document.createElement('div');
d.className='day'+(selDays.indexOf(i)>=0?' sel':'');d.textContent=t('dayS')[i];
d.onclick=function(){var p=selDays.indexOf(i);
if(p>=0)selDays.splice(p,1);else selDays.push(i);renderDays()};b.appendChild(d)})(i)}

function render(){if(!ST)return;
['on','off','eco'].forEach(function(b){var s=$('st_'+b),
ok=ST.codes&&ST.codes[b]&&ST.codes[b].set;
s.textContent=ok?t('recorded'):t('empty');s.className='st'+(ok?' on':'')});
var w=ST.wifi||{};$('wst').textContent=w.connected?t('conn'):t('noconn');
$('wst').style.color=w.connected?'var(--ok)':'var(--bad)';
$('wip').textContent=w.connected?w.ip:'-';
var tt=ST.time||{};
$('now').textContent=tt.valid?new Date(tt.epoch*1000).toLocaleString(loc()):'--:--';
$('clock').textContent=$('now').textContent;
var g=ST.genset||{};
$('gled').className='led'+(g.detected?' on':'');
$('gdet').textContent=g.detected?t('gsDet'):t('gsNo');
$('gdet').style.color=g.detected?'var(--ok)':'var(--mut)';
var r=ST.remote||{};
$('rled').className='led'+(r.mqtt?' on':'');
$('rst').textContent=r.mqtt?t('rOn'):t('rOff');
$('rst').style.color=r.mqtt?'var(--ok)':'var(--mut)';
if(r.claimed&&r.code){$('rlinkbox').style.display='block';
$('rwait').style.display='none';$('rerr').style.display='none';
$('rlink').value='https://er.my.to/r/'+r.code}   // always show the domain link
else{$('rlinkbox').style.display='none';$('rwait').style.display='block';
var rc=r.lastRc|0,e=$('rerr');
if(rc===0){e.style.display='none'}
else{e.style.display='block';
e.textContent=rc<0?t('rErrNet'):rc==403?t('rErr403'):t('rErrHttp')+rc+')'}}
$('pinst').textContent=ST.linkPinSet?t('pinOn'):t('pinOff');
$('pinst').style.color=ST.linkPinSet?'var(--ok)':'var(--mut)';
var sl=$('slist');sl.innerHTML='';var arr=ST.schedules||[];
if(!arr.length){sl.innerHTML='<div class="empty">'+t('none')+'</div>';return}
arr.forEach(function(s){var d=document.createElement('div');d.className='sched';
var days=(s.days||[]).map(function(i){return t('dayS')[i]}).join(' ');
d.innerHTML='<div><b>'+t('actS')[s.action]+'</b> '+
String(s.hour).padStart(2,'0')+':'+String(s.min).padStart(2,'0')+
'<div class="meta">'+days+'</div></div>';
var x=document.createElement('button');x.className='del';x.textContent='×';
x.onclick=function(){delSched(s.id)};d.appendChild(x);sl.appendChild(d)})}

var first=true;
async function refresh(){try{var r=await fetch('/api/status');ST=await r.json();
if(first){first=false;var tt=ST.time||{};
if(tt.tz)$('t_tz').value=tt.tz;
$('tm_ntp').checked=!!tt.ntp;$('tm_man').checked=!tt.ntp;manualBox();
$('ledon').checked=ST.ledOn!==false;
var g=ST.genset||{};
var el=$('gs_'+(g.mode=='off'?'off':g.mode=='eco'?'eco':'dis'));if(el)el.checked=true;
var om=g.offMode,oe=$('gso_'+(om=='on'?'on':om=='off'?'off':om=='eco'?'eco':'dis'));if(oe)oe.checked=true;
$('g_ecoon').checked=!!g.ecoOn;
if(g.delay!=null)$('g_delay').value=g.delay;
if(g.ssid)$('g_ssid').value=g.ssid;
wScan(1)}
render()}catch(e){}}

async function doSend(b){if(ST&&ST.codes&&ST.codes[b]&&!ST.codes[b].set){toast(t('noCode'));return}
try{var r=await fetch('/api/send?btn='+b,{method:'POST'});
toast(r.ok?t('queued'):t('noCode'))}catch(e){toast(t('err'))}}

var recIv=null;
async function doRec(b){var m=$('recmsg');
if(recIv){clearInterval(recIv);recIv=null}   // drop any previous button's window
var seq0=(ST&&ST.lastCapture&&ST.lastCapture.seq)||0;   // wait for a NEW capture
try{await fetch('/api/record?btn='+b,{method:'POST'})}catch(e){toast(t('err'));return}
m.textContent=t('recording')+' (30)';m.style.display='block';
var n=0,iv=recIv=setInterval(async function(){n++;
m.textContent=t('recording')+' ('+Math.max(0,30-n)+')';
await refresh();
var lc=ST&&ST.lastCapture;
var isNew=lc&&lc.seq!==seq0&&lc.btn==b;
var info=(lc&&lc.btn==b&&lc.proto)?' ('+lc.proto+', '+lc.len+')':'';
if(isNew){clearInterval(iv);recIv=null;m.style.display='none';toast(t('recOk')+info);return}
if(n>=30){clearInterval(iv);recIv=null;m.style.display='none';
toast(lc&&lc.btn==b&&lc.overflow?t('recOvf'):t('recFail'))}},1000)}

async function addSched(){if(!selDays.length){toast(t('pickDay'));return}
var tm=$('s_time').value.split(':');
try{var r=await fetch('/api/schedule',{method:'POST',
body:JSON.stringify({action:$('s_act').value,hour:+tm[0],min:+tm[1],days:selDays})});
if(r.ok){toast(t('saved'));refresh()}else toast(t(r.status==409?'schedFull':'err'))}catch(e){toast(t('err'))}}
async function delSched(id){try{await fetch('/api/schedule?id='+id,{method:'DELETE'});
refresh()}catch(e){toast(t('err'))}}

var scanTries=0;
async function wScan(force){
if(force)scanTries=0;
try{var r=await fetch('/api/scan');var s=await r.json();
var sel=$('w_sel'),cur=sel.value;
if(s.networks&&s.networks.length){
s.networks.sort(function(a,b){return b.db-a.db});
sel.innerHTML='';
s.networks.forEach(function(nw){var o=document.createElement('option');
o.value=nw.n;o.textContent=nw.n;sel.appendChild(o)});
var oo=document.createElement('option');oo.value='__other';
oo.textContent=t('otherNet');sel.appendChild(oo);
var want=cur&&cur!='__other'?cur:((ST&&ST.wifi&&ST.wifi.ssid)||'');
if(want){var found=false;
for(var i=0;i<sel.options.length;i++)if(sel.options[i].value===want){found=true;break}
if(!found){var o2=document.createElement('option');o2.value=want;
o2.textContent=want;sel.insertBefore(o2,sel.firstChild)}
sel.value=want}
wSel()}
else if(scanTries++<6)setTimeout(function(){wScan(0)},2000)
}catch(e){}}
function wSel(){$('w_ssid').style.display=($('w_sel').value=='__other')?'block':'none'}
function wName(){var sel=$('w_sel');
return (sel&&sel.value&&sel.value!='__other')?sel.value:$('w_ssid').value}

async function wifiSave(){var n=wName();if(!n){toast(t('err'));return}
try{var r=await fetch('/api/wifi',{method:'POST',
body:JSON.stringify({ssid:n,pass:$('w_pass').value})});
toast(r.ok?t('saved'):t('err'));setTimeout(refresh,4000)}catch(e){toast(t('err'))}}
async function wifiForget(){try{await fetch('/api/wifi',{method:'DELETE'});
$('w_ssid').value='';$('w_pass').value='';toast(t('saved'));refresh()}catch(e){toast(t('err'))}}

async function ledSave(){try{await fetch('/api/led',{method:'POST',
body:JSON.stringify({ledOn:$('ledon').checked})});toast(t('saved'))}catch(e){toast(t('err'))}}

function togglePinForm(){var f=$('pinform');f.style.display=f.style.display==='none'?'block':'none'}
async function savePin(){var p=$('pin_new').value.trim();
if(!/^[0-9]{4}$/.test(p)){toast(t('err'));return}
try{var r=await fetch('/api/linkpin',{method:'POST',body:JSON.stringify({pin:p})});
toast(r.ok?t('saved'):t('err'));$('pin_new').value='';togglePinForm();setTimeout(refresh,500)}
catch(e){toast(t('err'))}}
async function removePin(){
try{var r=await fetch('/api/linkpin',{method:'POST',body:JSON.stringify({pin:''})});
toast(r.ok?t('saved'):t('err'));$('pin_new').value='';togglePinForm();setTimeout(refresh,500)}
catch(e){toast(t('err'))}}
async function gsSave(){
var m=document.querySelector('input[name="gs"]:checked').value;
var om=document.querySelector('input[name="gso"]:checked').value;
try{var r=await fetch('/api/genset',{method:'POST',body:JSON.stringify(
{mode:m,offMode:om,ecoOn:$('g_ecoon').checked,delay:Math.max(0,parseInt($('g_delay').value)||0),ssid:$('g_ssid').value||'GENSET_ACTIVE'})});
toast(r.ok?t('saved'):t('err'));setTimeout(refresh,500)}catch(e){toast(t('err'))}}

function copyLink(){var i=$('rlink');i.select();i.setSelectionRange(0,200);
try{navigator.clipboard.writeText(i.value).then(function(){toast(t('copied'))},
function(){document.execCommand('copy');toast(t('copied'))})}
catch(e){document.execCommand('copy');toast(t('copied'))}}

function manualBox(){$('manbox').style.display=$('tm_man').checked?'block':'none'}
async function timeSave(){var body={ntp:$('tm_ntp').checked,tz:$('t_tz').value};
if(!body.ntp){if(!$('t_iso').value){toast(t('err'));return}body.iso=$('t_iso').value}
try{var r=await fetch('/api/time',{method:'POST',body:JSON.stringify(body)});
toast(r.ok?t('saved'):t('err'));setTimeout(refresh,1500)}catch(e){toast(t('err'))}}

async function factory(){if(!confirm(t('factoryMsg')))return;
try{await fetch('/api/factory-reset',{method:'POST'})}catch(e){}
setTimeout(function(){location.reload()},4000)}

var s='ar';try{s=localStorage.getItem('erl')||((navigator.language||'').slice(0,2)=='ko'?'ko':'ar')}catch(e){}
setLang(s);refresh();setInterval(refresh,5000);
</script></body></html>
)PORTAL";
