/* wizard_html.h -- ERemote first-run setup wizard (served as SETUP_HTML when
   the device is not provisioned, or on demand at /?setup=1).
   Step-by-step, Arabic default, RTL, no jargon. Steps: language -> record
   ON -> record OFF -> record ECO (skippable) -> Wi-Fi from a scanned list
   (skippable) -> generator (optional) -> link PIN (optional) -> done. The done
   screen asks about a fleet; only "Yes" opens the domain form.
   Uses /api/record, /api/send, /api/status, /api/scan, /api/wifi,
   /api/genset, /api/init. */
#pragma once

const char SETUP_HTML[] PROGMEM = R"WIZ(
<!DOCTYPE html><html lang="ar" dir="rtl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ERemote Setup</title><style>
:root{--b:#0f766e;--b2:#0ea5a4;--bg:#0b1220;--card:#131c2b;--line:#243244;
--txt:#f2f6fb;--mut:#b3c0d4;--ok:#86efac;--bad:#fca5a5;--warn:#fcd34d}
*{box-sizing:border-box}
body{margin:0;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Tahoma,sans-serif;
font-size:17px;background:var(--bg);color:var(--txt);min-height:100vh;padding:16px;
display:flex;justify-content:center;align-items:flex-start}
.card{max-width:420px;width:100%;background:var(--card);border:1px solid var(--line);
border-radius:20px;padding:24px;margin-top:12px;box-shadow:0 10px 30px rgba(0,0,0,.4);
position:relative}
.langs{display:none;justify-content:flex-end;gap:4px;margin:-6px 0 10px}
.lang{padding:5px 10px;font-size:12px;font-weight:600;background:var(--line);border:0;
border-radius:10px;color:var(--txt);cursor:pointer;font-family:inherit}
.lang.on{background:var(--b);color:#fff}
html:lang(ko) body{word-break:keep-all;overflow-wrap:break-word}
.big3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:10px;margin-top:6px}
.big3 button{padding:19px 0;font-size:18px}
.dots{display:flex;gap:7px;justify-content:center;margin:2px 0 18px}
.dot{width:9px;height:9px;border-radius:50%;background:#28374b}
.dot.act{background:var(--b2);box-shadow:0 0 8px rgba(14,165,164,.7)}
.dot.done{background:#3d6b52}
h1{font-size:24px;margin:0 0 10px;text-align:center}
p{color:var(--mut);font-size:16.5px;line-height:1.8;margin:0 0 16px;text-align:center}
.logo{width:56px;height:56px;border-radius:16px;margin:4px auto 14px;
background:linear-gradient(135deg,var(--b),var(--b2));display:grid;place-items:center}
.logo svg{width:30px;height:30px;color:#fff}
button{border:0;border-radius:14px;padding:15px;font-size:17px;font-weight:700;
color:#fff;background:var(--b);cursor:pointer;font-family:inherit}
button:disabled{opacity:.5}
.pri{width:100%;margin-top:6px}
.sec{width:100%;margin-top:10px;background:var(--line)}
.ghost{display:block;width:100%;background:none;color:var(--mut);font-weight:600;
font-size:15px;margin-top:12px;text-decoration:underline;padding:8px}
.big2{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-top:6px}
.big2 button{padding:19px 0;font-size:19px}
.scene{display:block;width:100%;max-width:320px;margin:4px auto 12px}
.scene .w{opacity:0;animation:wv 2.4s ease-out infinite}
@keyframes wv{0%{opacity:0;transform:translateX(0)}8%{opacity:1}50%{opacity:1;transform:translateX(82px)}58%,100%{opacity:0;transform:translateX(90px)}}
.scene .hl{opacity:0;animation:hl 2.4s infinite}
@keyframes hl{0%{opacity:0}6%{opacity:1}30%,100%{opacity:0}}
.scene .bt{fill:var(--c,#5eead4);animation:bt 2.4s infinite}
@keyframes bt{0%{fill:#fff}22%{fill:var(--c,#5eead4)}}
.scene .rg{opacity:0;animation:rg 2.4s infinite}
@keyframes rg{0%,40%{opacity:0;transform:scale(.6)}52%{opacity:1}80%,100%{opacity:0;transform:scale(1.9)}}
.scene .led{animation:ld 1.6s infinite}
@keyframes ld{0%,100%{opacity:.25}50%{opacity:1}}
.scene .fl{opacity:0;animation:fl 2.4s infinite}
@keyframes fl{0%,45%{opacity:0;transform:translateY(-4px)}60%{opacity:1}100%{opacity:0;transform:translateY(14px)}}
.scene .pd{fill:#334155;animation:pd 2.4s infinite}
@keyframes pd{0%{fill:#334155}6%,88%{fill:#5eead4}100%{fill:#334155}}
.scene .sh{animation:sh 2.4s infinite}
@keyframes sh{0%,55%{transform:translateY(-8px)}62%,100%{transform:translateY(0)}}
.scene .bar{transform-box:fill-box;transform-origin:50% 100%;animation:br 1.6s ease-in-out infinite}
@keyframes br{50%{transform:scaleY(.4)}}
@media(prefers-reduced-motion:reduce){.scene *{animation:none!important}}
.okmark{width:78px;height:78px;border-radius:50%;margin:20px auto;background:#123527;
display:grid;place-items:center;font-size:36px;color:var(--ok)}
.st{text-align:center;font-size:16.5px;min-height:1.4em;margin:4px 0 10px}
.st.ok{color:var(--ok)}.st.bad{color:var(--bad)}.st.warn{color:var(--warn)}
.count{text-align:center;font-size:34px;font-weight:800;color:var(--b2);
margin:2px 0 8px;font-variant-numeric:tabular-nums}
input,select{width:100%;padding:13px;margin:6px 0 10px;border:1px solid var(--line);
border-radius:10px;background:var(--bg);color:var(--txt);font-size:17px;font-family:inherit}
label{display:block;font-size:14px;color:var(--mut)}
.netlist{border:1px solid var(--line);border-radius:12px;overflow:hidden;margin:6px 0}
.net{display:flex;justify-content:space-between;align-items:center;gap:10px;
padding:15px 13px;border-bottom:1px solid var(--line);cursor:pointer;font-size:17px}
.net:last-child{border-bottom:0}
.net:active{background:#1a2534}
.net .m{color:var(--mut);font-size:13px;direction:ltr;flex:none}
.radio{display:flex;align-items:center;gap:9px;margin:12px 0;font-size:17px}
.radio input{width:auto;margin:0;transform:scale(1.25)}
.sum{font-size:16px;line-height:2.1;margin:0 0 14px}
.sum b{color:var(--ok)}
.spin{width:26px;height:26px;border:3px solid var(--line);border-top-color:var(--b2);
border-radius:50%;margin:14px auto;animation:sp 1s linear infinite}
@keyframes sp{to{transform:rotate(360deg)}}
.linkrow{display:flex;gap:8px;margin:4px 0 10px}
.linkrow input{direction:ltr;text-align:left;font-size:15px;margin:0}
.linkrow button{flex:none;background:var(--line)}
</style></head><body>
<div class="card">
  <div class="langs" id="langs"><button class="lang" data-l="ar" onclick="setLang('ar',true)">عربي</button><button class="lang" data-l="en" onclick="setLang('en',true)">EN</button><button class="lang" data-l="ko" onclick="setLang('ko',true)">한국어</button></div>
  <div class="dots" id="dots" style="display:none"></div>
  <div id="scr"></div>
</div>
<script>
var D={
en:{
 bn_on:'ON',bn_off:'OFF',bn_eco:'ECO',
 wTitle:'Welcome to ERemote',wSub:'Your smart AC remote. Setup takes about two minutes. Choose your language:',
 introTitle:'Before we start',
 introBody:'Get your AC remote. You’ll point it at the black dot and press one button at a time.',
 introBtn:'I have the remote — let’s go',
 recTitle:'Record the {B} button',
 recHow:'Point the AC remote at the black dot, then press {B} once.',
 listening:'Listening… press the button now',
 recOk:'Recorded successfully!',
 recPre:'This button is already recorded.',
 recFail:'Nothing received. Point the remote at the black dot and try again.',
 recOvf:'Signal too long — try again from about 30 cm away.',
 test:'Test it on the AC',testSent:'Sent — did the AC respond?',
 rerec:'Record again',retry:'Try again',next:'Next',back:'Back',
 skipEco:'My remote has no ECO button — skip',
 skipRec:'Skip this button — set it up later',
 flQ:'Do you have a fleet of ERemotes?',dmTitle:'Building / fleet',
 dmDesc:'Type the same domain name and PIN on every ERemote. Then control them all from er.my.to/console.',
 dmName:'Domain name',dmPin:'4-digit PIN',dmBad:'Wrong PIN for this domain name.',dmLocked:'Too many wrong tries. Try again later.',
 pnTitle:'Protect your link with a PIN (optional)',
 pnDesc:'A PIN keeps your link private, even if someone knows the device code. Optional — you can add it later.',
 pnPin:'4-digit PIN',pnSkip:'Skip — no PIN',
 fTitle:'Connect to home Wi-Fi',
 fSub:'Choose your home Wi-Fi, so the clock and internet control work.',
 scanning:'Searching for networks…',refresh:'Search again',
 other:'Another network (type the name)…',wifiName:'Wi-Fi name',
 passFor:'Password for',connect:'Connect',
 connecting:'Connecting… the connection may blink for a few seconds — stay on this page.',
 connOk:'Connected!',connFail:'Could not connect. Check the password and try again.',
 skipWifi:'Skip for now',
 skipWarn:'Without Wi-Fi, the clock, schedules and internet control won’t work. Skip anyway?',
 skipYes:'Yes, skip',
 gTitle:'Neighborhood generator (optional)',
 gQ:'Is the GENSET_ACTIVE Wi-Fi emitter installed at your generator?',
 gNote:'A small separate device at the generator. Don’t have one? Choose No.',
 yes:'Yes',no:'No',
 gAction:'When the generator turns ON:',gActionOff:'When the generator turns OFF:',
 gsDis:'Disabled',gOn:'Turn the AC ON',gOff:'Turn the AC OFF',gEco:'Switch to ECO',
 ecoOn:'ECO: turn the AC on first, then ECO (needed on most units)',
 gDelay:'Delay before sending (seconds)',
 gSeen:'✓ Generator network is visible now',
 gNotSeen:'Generator network is not visible right now (that’s OK if the generator is off).',
 gSave:'Save and continue',
 dTitle:'All set!',
 dOn:'ON button',dOff:'OFF button',dEco:'ECO button',dWifi:'Wi-Fi',dGen:'Generator',
 done:'recorded',skipped:'skipped',connected:'connected',enabled:'enabled',disabled:'off',
 dNote:'Your control link will appear on the main page once the device connects.',
 dLink:'Your internet control link — save it and open it from anywhere:',
 dWarn:'⚠ Save this link NOW! The ERemote Wi-Fi closes in 5 minutes — after that, this link is the only way to control the AC.',
 copy:'Copy',copied:'Link copied.',
 fin:'Finished',
 delayS:['3 seconds','5 seconds','10 seconds','15 seconds','30 seconds','1 minute','2 minutes','5 minutes']},
ar:{
 bn_on:'التشغيل',bn_off:'الإطفاء',bn_eco:'الاقتصادي',
 wTitle:'أهلاً بك في ERemote',wSub:'جهاز التحكم الذكي بالمكيف. الإعداد يستغرق دقيقتين تقريباً. اختر لغتك:',
 introTitle:'قبل أن نبدأ',
 introBody:'أحضر ريموت المكيف. ستوجّهه نحو النقطة السوداء وتضغط زراً واحداً في كل مرة.',
 introBtn:'الريموت بيدي — لنبدأ',
 recTitle:'تسجيل زر {B}',
 recHow:'وجّه ريموت المكيف نحو النقطة السوداء، ثم اضغط زر {B} مرة واحدة.',
 listening:'جارٍ الاستماع… اضغط الزر الآن',
 recOk:'تم التسجيل بنجاح!',
 recPre:'هذا الزر مسجَّل مسبقاً.',
 recFail:'لم يصل شيء. وجّه الريموت نحو النقطة السوداء وحاول مجدداً.',
 recOvf:'الإشارة طويلة جداً — حاول من مسافة ٣٠ سم تقريباً.',
 test:'جرّبه على المكيف',testSent:'تم الإرسال — هل استجاب المكيف؟',
 rerec:'إعادة التسجيل',retry:'حاول مجدداً',next:'التالي',back:'رجوع',
 skipEco:'الريموت لا يحتوي على زر اقتصادي — تخطَّ',
 skipRec:'تخطَّ هذا الزر — أعدّه لاحقاً',
 flQ:'هل لديك أكثر من جهاز ERemote؟',dmTitle:'مبنى / أسطول',
 dmDesc:'اكتب نفس اسم النطاق ونفس الرمز على كل جهاز، ثم تحكم بها كلها من er.my.to/console.',
 dmName:'اسم النطاق',dmPin:'رمز من ٤ أرقام',dmBad:'الرمز خاطئ لهذا النطاق.',dmLocked:'محاولات خاطئة كثيرة. حاول لاحقاً.',
 pnTitle:'احمِ رابطك برمز PIN (اختياري)',
 pnDesc:'رمز PIN يحمي رابطك حتى لو عرف أحد رمز الجهاز. اختياري — يمكنك إضافته لاحقاً.',
 pnPin:'رمز من ٤ أرقام',pnSkip:'تخطَّ — بدون رمز',
 fTitle:'الاتصال بواي فاي المنزل',
 fSub:'اختر شبكة الواي فاي في منزلك، لتعمل الساعة والتحكم عبر الإنترنت.',
 scanning:'جارٍ البحث عن الشبكات…',refresh:'إعادة البحث',
 other:'شبكة أخرى (اكتب الاسم)…',wifiName:'اسم شبكة الواي فاي',
 passFor:'كلمة مرور',connect:'اتصال',
 connecting:'جارٍ الاتصال… قد ينقطع الاتصال لثوانٍ قليلة — ابقَ في هذه الصفحة.',
 connOk:'تم الاتصال!',connFail:'تعذّر الاتصال. تحقق من كلمة المرور وحاول مجدداً.',
 skipWifi:'تخطَّ الآن',
 skipWarn:'بدون واي فاي لن تعمل الساعة والجدولة والتحكم عبر الإنترنت. هل تريد التخطي؟',
 skipYes:'نعم، تخطَّ',
 gTitle:'مولّدة الحي (اختياري)',
 gQ:'هل تم تركيب جهاز بث GENSET_ACTIVE عند المولّدة؟',
 gNote:'جهاز صغير منفصل عند المولّدة. ليس لديك؟ اختر لا.',
 yes:'نعم',no:'لا',
 gAction:'عند تشغيل المولّدة:',gActionOff:'عند إطفاء المولّدة:',
 gsDis:'معطَّل',gOn:'تشغيل المكيف',gOff:'إطفاء المكيف',gEco:'التحويل للوضع الاقتصادي',
 ecoOn:'الاقتصادي: شغّل المكيف أولاً ثم حوّله للاقتصادي (لازم لأغلب المكيفات)',
 gDelay:'التأخير قبل الإرسال (بالثواني)',
 gSeen:'✓ شبكة المولّدة مرئية الآن',
 gNotSeen:'شبكة المولّدة غير مرئية حالياً (هذا طبيعي إذا كانت المولّدة مطفأة).',
 gSave:'حفظ ومتابعة',
 dTitle:'اكتمل الإعداد!',
 dOn:'زر التشغيل',dOff:'زر الإطفاء',dEco:'الزر الاقتصادي',dWifi:'الواي فاي',dGen:'المولّدة',
 done:'مسجَّل',skipped:'تم تخطيه',connected:'متصل',enabled:'مفعَّل',disabled:'معطَّل',
 dNote:'سيظهر رابط التحكم في الصفحة الرئيسية بعد اتصال الجهاز.',
 dLink:'رابط التحكم عبر الإنترنت الخاص بك — احفظه وافتحه من أي مكان:',
 dWarn:'⚠ احفظ هذا الرابط الآن! ستُغلق شبكة ERemote خلال ٥ دقائق — بعدها يمكنك التحكم بالمكيف عبر هذا الرابط فقط.',
 copy:'نسخ',copied:'تم نسخ الرابط.',
 fin:'انتهيت',
 delayS:['٣ ثوانٍ','٥ ثوانٍ','١٠ ثوانٍ','١٥ ثانية','٣٠ ثانية','دقيقة واحدة','دقيقتان','٥ دقائق']},
ko:{
 bn_on:'켜기',bn_off:'끄기',bn_eco:'ECO',
 wTitle:'ERemote에 오신 걸 환영해요',wSub:'내 손안의 스마트 에어컨 리모컨. 설정은 2분 정도 걸려요. 언어를 선택하세요:',
 introTitle:'시작하기 전에',
 introBody:'에어컨 리모컨을 가져오세요. 기기의 검은 점을 향해 버튼을 하나씩 누르면 돼요.',
 introBtn:'리모컨 준비 완료 — 시작!',
 recTitle:'{B} 버튼 등록',
 recHow:'에어컨 리모컨을 검은 점에 향하게 하고 {B} 버튼을 한 번 누르세요.',
 listening:'신호를 기다리는 중… 지금 버튼을 누르세요',
 recOk:'등록 완료!',
 recPre:'이미 등록된 버튼이에요.',
 recFail:'신호를 받지 못했어요. 리모컨을 검은 점에 향하게 하고 다시 시도하세요.',
 recOvf:'신호가 너무 길어요 — 30cm 정도 떨어져서 다시 시도하세요.',
 test:'에어컨에 테스트하기',testSent:'전송했어요 — 에어컨이 반응했나요?',
 rerec:'다시 등록',retry:'다시 시도',next:'다음',back:'뒤로',
 skipEco:'내 리모컨엔 ECO 버튼이 없어요 — 건너뛰기',
 skipRec:'이 버튼은 건너뛰기 — 나중에 설정',
 flQ:'ERemote가 여러 대인가요?',dmTitle:'건물 / 여러 대 관리',
 dmDesc:'모든 기기에 같은 도메인 이름과 PIN을 입력하세요. 그러면 er.my.to/console에서 한 번에 제어할 수 있어요.',
 dmName:'도메인 이름',dmPin:'4자리 PIN',dmBad:'이 도메인의 PIN이 아니에요.',dmLocked:'잘못된 시도가 너무 많아요. 나중에 다시 시도하세요.',
 pnTitle:'링크를 PIN으로 보호하기 (선택)',
 pnDesc:'PIN을 설정하면 기기 코드를 아는 사람도 내 링크를 열 수 없어요. 선택 사항이며 나중에 추가할 수 있어요.',
 pnPin:'4자리 PIN',pnSkip:'건너뛰기 — PIN 없이',
 fTitle:'집 Wi-Fi에 연결',
 fSub:'집 Wi-Fi를 선택하세요. 그래야 시계와 인터넷 제어가 작동해요.',
 scanning:'네트워크 검색 중…',refresh:'다시 검색',
 other:'다른 네트워크 (이름 직접 입력)…',wifiName:'Wi-Fi 이름',
 passFor:'Wi-Fi 비밀번호',connect:'연결',
 connecting:'연결 중… 몇 초 동안 연결이 끊길 수 있어요 — 이 페이지에서 기다려 주세요.',
 connOk:'연결됐어요!',connFail:'연결하지 못했어요. 비밀번호를 확인하고 다시 시도하세요.',
 skipWifi:'지금은 건너뛰기',
 skipWarn:'Wi-Fi 없이는 시계, 예약, 인터넷 제어가 작동하지 않아요. 그래도 건너뛸까요?',
 skipYes:'네, 건너뛰기',
 gTitle:'동네 발전기 (선택)',
 gQ:'발전기에 GENSET_ACTIVE Wi-Fi 송출기가 설치되어 있나요?',
 gNote:'발전기 쪽에 따로 설치하는 작은 기기예요. 없다면 “아니요”를 선택하세요.',
 yes:'예',no:'아니요',
 gAction:'발전기가 켜질 때:',gActionOff:'발전기가 꺼질 때:',
 gsDis:'사용 안 함',gOn:'에어컨 켜기',gOff:'에어컨 끄기',gEco:'ECO로 전환',
 ecoOn:'ECO: 에어컨을 먼저 켠 다음 ECO로 전환 (대부분의 기종에서 필요)',
 gDelay:'전송 전 대기 시간 (초)',
 gSeen:'✓ 발전기 네트워크가 지금 보여요',
 gNotSeen:'지금은 발전기 네트워크가 보이지 않아요 (발전기가 꺼져 있다면 정상이에요).',
 gSave:'저장하고 계속',
 dTitle:'설정 완료!',
 dOn:'켜기 버튼',dOff:'끄기 버튼',dEco:'ECO 버튼',dWifi:'Wi-Fi',dGen:'발전기',
 done:'등록됨',skipped:'건너뜀',connected:'연결됨',enabled:'사용 중',disabled:'꺼짐',
 dNote:'기기가 연결되면 메인 페이지에 제어 링크가 표시돼요.',
 dLink:'나만의 인터넷 제어 링크 — 저장해 두고 어디서든 열어 보세요:',
 dWarn:'⚠ 지금 이 링크를 꼭 저장하세요! ERemote Wi-Fi는 5분 뒤에 꺼지고, 그 이후에는 이 링크로만 에어컨을 제어할 수 있어요.',
 copy:'복사',copied:'링크를 복사했어요.',
 fin:'완료',
 delayS:['3초','5초','10초','15초','30초','1분','2분','5분']}};
var DELAYS=[3,5,10,15,30,60,120,300];
/* Animated picture per step. The ESP only serves these bytes from flash; the phone
   animates. PIC = Blender renders of the real case and of a generic white AC remote
   (24-colour PNG). Never mirrored for RTL: the holes must match the real case. */
var PIC={remote:'data:image/png;base64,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',
case:'data:image/png;base64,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'};
function pic(n,x,y,w,h){return '<image href="'+PIC[n]+'" x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'"/>'}
function rp(n,f){for(var i=0,o='';i<n;i++)o+=f(i);return o}
var BX='fill="#e6ebf2" stroke="#97a3b4" stroke-width="2"';
var SH={
remote:pic('remote',2,38.7,104,40.2)+'<circle class="bt" cx="48.3" cy="55.3" r="6.3"/><circle cx="205" cy="55" r="3.6"/><circle cx="205" cy="55" r="8.5" fill="none" stroke="#0d9488" stroke-width="2.5"/>',
router:'<path d="M26 44L18 18M84 44L92 18" stroke="#97a3b4" stroke-width="4" stroke-linecap="round"/><rect x="6" y="42" width="98" height="28" rx="8" '+BX+'/><g fill="#0f9f6e">'+
rp(3,function(i){return '<circle class="led" style="animation-delay:'+i*.4+'s" cx="'+(24+i*16)+'" cy="56" r="4"/>'})+'</g>',
gen:'<g fill="#64748b"><circle cx="24" cy="82" r="7"/><circle cx="86" cy="82" r="7"/></g><path d="M22 32v-8h66v8" fill="none" stroke="#97a3b4" stroke-width="4" stroke-linejoin="round"/><rect x="6" y="32" width="98" height="48" rx="9" '+BX+'/><polygon class="led" points="60,37 42,58 54,58 49,75 68,52 56,52" fill="#f59e0b"/>',
ac:'<rect x="4" y="30" width="102" height="42" rx="9" '+BX+'/><path d="M14 60h82" stroke="#97a3b4" stroke-width="3" stroke-linecap="round"/><circle class="led" cx="94" cy="41" r="3.5" fill="#0f9f6e"/><g stroke="#7dd3fc" stroke-width="4" stroke-linecap="round">'+
rp(3,function(i){return '<path class="fl" style="animation-delay:'+i*.25+'s" d="M'+(29+i*26)+' 80v10"/>'})+'</g>'};
var WV='<defs><radialGradient id="hg"><stop offset="0" stop-color="#5eead4"/><stop offset="1" stop-color="#5eead4" stop-opacity="0"/></radialGradient></defs>'+
'<circle class="hl" cx="108" cy="55" r="16" fill="url(#hg)"/><g transform="translate(110 55)" fill="none" stroke="#5eead4" stroke-linecap="round">'+
rp(3,function(i){return '<g class="w" style="animation-delay:'+i*.22+'s"><path d="M0-15Q12 0 0 15" stroke-width="7" opacity=".25"/><path d="M0-15Q12 0 0 15" stroke-width="3"/></g>'})+'</g>';
var RG='<g transform="translate(205 55)"><circle class="rg" r="11" fill="none" stroke="#14b8a6" stroke-width="3"/></g>';
function svg(x,c){return '<svg class="scene" viewBox="0 0 280 110" aria-hidden="true"'+(c?' style="--c:'+c+'"':'')+'>'+x+'</svg>'}
/* thing on the left -> waves -> ERemote; the AC scene runs the waves the other way */
function scn(a,c){return svg(pic('case',188,25,88,59)+SH[a]+(a=='ac'?'<g transform="translate(310 0) scale(-1 1)">'+WV+'</g>':WV+RG),c)}
var CLR={on:'#22c55e',off:'#ef4444',eco:'#f59e0b'};
/* PIN: four dots fill in, the padlock clicks shut */
var PINSC=svg('<g transform="translate(140 0)"><path class="sh" d="M-13 44v-12a13 13 0 0 1 26 0v12" fill="none" stroke="#97a3b4" stroke-width="5" stroke-linecap="round"/><rect x="-24" y="42" width="48" height="38" rx="9" '+BX+'/><circle cy="58" r="5" fill="#0f766e"/><path d="M0 60v8" stroke="#0f766e" stroke-width="3" stroke-linecap="round"/>'+
rp(4,function(i){return '<circle class="pd" style="animation-delay:'+i*.3+'s" cx="'+(-33+i*22)+'" cy="98" r="5"/>'})+'</g>');
/* Fleet: several ERemotes report to one screen */
var FLEETSC=svg('<path d="M28 46V74H186M76 46V74M124 46V74" fill="none" stroke="#475569" stroke-width="2"/>'+
rp(3,function(i){return pic('case',6+i*48,20,44,29.5)+'<circle class="led" style="animation-delay:'+i*.5+'s" cx="'+(28+i*48)+'" cy="12" r="4" fill="#86efac"/>'})+
'<path d="M228 82v12M210 95h36" stroke="#97a3b4" stroke-width="4" stroke-linecap="round"/><rect x="182" y="24" width="92" height="58" rx="8" '+BX+'/><g fill="#0f9f8f">'+
rp(4,function(i){var y=[20,34,16,27][i];return '<rect class="bar" style="animation-delay:'+i*.25+'s" x="'+(196+i*18)+'" y="'+(72-y)+'" width="11" height="'+y+'" rx="2"/>'})+'</g>');

var L='ar',ST=null,cur='welcome',timers=[];
var wifiPicked='',wifiSec=true,wifiSkipped=false,ecoSkipped=false,gsChoice=null;

function t(k){return D[L][k]}
function $(id){return document.getElementById(id)}
function h(html){$('scr').innerHTML=html}
function esc(s){return s.replace(/&/g,'&amp;').replace(/</g,'&lt;')}   // Wi-Fi names are written by strangers
function clearTimers(){timers.forEach(clearInterval);timers=[]}
function every(ms,fn){var iv=setInterval(fn,ms);timers.push(iv);return iv}

function markLang(l){var b=$('langs').children;for(var i=0;i<b.length;i++)b[i].className='lang'+(b[i].getAttribute('data-l')==l?' on':'')}
function setLang(l,rerender){L=l;try{localStorage.setItem('erl',l)}catch(e){}
document.documentElement.lang=l;document.documentElement.dir=(l=='ar')?'rtl':'ltr';
markLang(l);
if(rerender)go(cur)}

async function getStatus(){try{var r=await fetch('/api/status');ST=await r.json()}catch(e){}}
function codeSet(b){return !!(ST&&ST.codes&&ST.codes[b]&&ST.codes[b].set)}

/* ---------- navigation ---------- */
var STEPS=['on','off','eco','wifi','genset','pin','done'];
function dots(i){var d=$('dots');d.style.display='flex';d.innerHTML='';
for(var k=0;k<STEPS.length;k++){var s=document.createElement('div');
s.className='dot'+(k<i?' done':k==i?' act':'');d.appendChild(s)}}
function go(id){clearTimers();cur=id;
if(id=='welcome')showWelcome();
else if(id=='intro')showIntro();
else if(id=='on'||id=='off'||id=='eco')showRecord(id);
else if(id=='wifi')showWifi();
else if(id=='genset')showGenset();
else if(id=='domain')showDomain();
else if(id=='pin')showLinkPin();
else if(id=='done')showDone()}
function nextOf(id){return STEPS[STEPS.indexOf(id)+1]}

/* ---------- welcome ---------- */
function showWelcome(){$('dots').style.display='none';$('langs').style.display='none';
h('<div class="logo"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><path d="M4 6h16v9H4z"/><path d="M8 19h8M12 15v4"/><circle cx="8" cy="10.5" r="1"/><path d="M12 9v3M16 9v3"/></svg></div>'+
'<h1>'+t('wTitle')+'</h1><p>'+t('wSub')+'</p>'+
'<div class="big3"><button onclick="pickLang(\'ar\')">العربية</button>'+
'<button onclick="pickLang(\'en\')">English</button>'+
'<button onclick="pickLang(\'ko\')">한국어</button></div>')}
function pickLang(l){setLang(l,false);$('langs').style.display='flex';go('intro')}

/* ---------- intro (what's about to happen) ---------- */
function showIntro(){$('dots').style.display='none';
h(scn('remote')+
'<h1>'+t('introTitle')+'</h1><p>'+t('introBody')+'</p>'+
'<button class="pri" onclick="go(\'on\')">'+t('introBtn')+'</button>')}

/* ---------- record steps ---------- */
function recHdr(b){return '<h1>'+t('recTitle').replace('{B}',t('bn_'+b))+'</h1>'}
function showRecord(b){dots(STEPS.indexOf(b));
if(codeSet(b)){renderRecDone(b,true);return}
startRec(b)}
function startRec(b){
clearTimers();                    // drop any prior record window still polling
h(recHdr(b)+'<p>'+t('recHow').replace('{B}',t('bn_'+b))+'</p>'+
scn('remote',CLR[b])+'<div class="count" id="cnt">30</div>'+
'<div class="st" id="rst">'+t('listening')+'</div>'+
'<button class="ghost" onclick="go(nextOf(\''+b+'\'))">'+t(b=='eco'?'skipEco':'skipRec')+'</button>');
var seq0=(ST&&ST.lastCapture&&ST.lastCapture.seq)||0;   // baseline; wait for a NEW capture
fetch('/api/record?btn='+b,{method:'POST'}).catch(function(){});
var n=0;
every(1000,async function(){n++;
var c=$('cnt');if(c)c.textContent=Math.max(0,30-n);
await getStatus();
var lc=ST&&ST.lastCapture;
if(lc&&lc.seq!==seq0&&lc.btn==b){clearTimers();renderRecDone(b,false);return}
if(n>=30){clearTimers();
var lc=ST&&ST.lastCapture,ovf=lc&&lc.btn==b&&lc.overflow;
h(recHdr(b)+'<div class="okmark" style="background:#3a1d1d;color:var(--bad)">✗</div>'+
'<div class="st bad">'+(ovf?t('recOvf'):t('recFail'))+'</div>'+
'<button class="pri" onclick="startRec(\''+b+'\')">'+t('retry')+'</button>'+
'<button class="ghost" onclick="go(nextOf(\''+b+'\'))">'+t(b=='eco'?'skipEco':'skipRec')+'</button>')}})}
function renderRecDone(b,pre){
var lc=ST&&ST.lastCapture,info=(lc&&lc.btn==b&&lc.proto)?' ('+lc.proto+')':'';
h(recHdr(b)+'<div class="okmark">✓</div>'+
'<div class="st ok">'+(pre?t('recPre'):t('recOk')+info)+'</div>'+
'<button class="pri" onclick="go(nextOf(\''+b+'\'))">'+t('next')+'</button>'+
'<button class="sec" onclick="testBtn(\''+b+'\')">'+t('test')+'</button>'+
'<button class="ghost" onclick="startRec(\''+b+'\')">'+t('rerec')+'</button>')}
async function testBtn(b){try{await fetch('/api/send?btn='+b,{method:'POST'})}catch(e){}
var e=document.querySelector('.st');if(e){e.textContent=t('testSent');e.className='st warn'}}

/* ---------- wifi step ---------- */
function bars(db){return db>=-60?'▂▄▆█':db>=-70?'▂▄▆':db>=-80?'▂▄':'▂'}
function showWifi(){dots(3);
if(ST&&ST.wifi&&ST.wifi.connected){
h('<h1>'+t('fTitle')+'</h1><div class="okmark">✓</div>'+
'<div class="st ok">'+t('connOk')+' ('+esc(ST.wifi.ssid||'')+')</div>'+
'<button class="pri" onclick="go(\'genset\')">'+t('next')+'</button>'+
'<button class="ghost" onclick="renderWifiList()">'+t('refresh')+'</button>');return}
renderWifiList()}
function renderWifiList(){clearTimers();
h(scn('router')+'<h1>'+t('fTitle')+'</h1><p>'+t('fSub')+'</p>'+
'<div class="spin" id="wspin"></div><div class="netlist" id="nets" style="display:none"></div>'+
'<button class="sec" id="wref" style="display:none" onclick="renderWifiList()">'+t('refresh')+'</button>'+
'<button class="ghost" onclick="wifiSkipAsk()">'+t('skipWifi')+'</button>');
var tries=0;
var poll=async function(){tries++;
try{var r=await fetch('/api/scan');var s=await r.json();
if(s.networks&&s.networks.length){clearTimers();
var el=$('nets');el.style.display='block';$('wspin').style.display='none';
$('wref').style.display='block';el.innerHTML='';
s.networks.sort(function(a,b){return b.db-a.db});
s.networks.forEach(function(nw){var d=document.createElement('div');d.className='net';
d.innerHTML='<span></span><span class="m">'+bars(nw.db)+(nw.sec?' 🔒':'')+'</span>';
d.firstChild.textContent=nw.n;
d.onclick=function(){showWifiPass(nw.n,nw.sec)};el.appendChild(d)});
var o=document.createElement('div');o.className='net';
o.innerHTML='<span style="color:var(--mut)">'+t('other')+'</span><span></span>';
o.onclick=function(){showWifiPass('',true)};el.appendChild(o)}
}catch(e){}
if(tries>=12)clearTimers()};
poll();every(2000,poll)}
function showWifiPass(name,sec){clearTimers();wifiPicked=name;wifiSec=sec;
h(scn('router')+'<h1>'+t('fTitle')+'</h1>'+
(name?'<p>'+t('passFor')+' <b style="color:var(--txt)">'+esc(name)+'</b></p>'
:'<label>'+t('wifiName')+'</label><input id="wname" maxlength="32">')+
(sec?'<input id="wpass" type="password" maxlength="64" placeholder="••••••••">':'')+
'<button class="pri" onclick="wifiConnect()">'+t('connect')+'</button>'+
'<button class="ghost" onclick="renderWifiList()">'+t('back')+'</button>')}
async function wifiConnect(){
var n=wifiPicked||($('wname')?$('wname').value.trim():'');if(!n)return;
var p=$('wpass')?$('wpass').value:'';
h(scn('router')+'<h1>'+t('fTitle')+'</h1><div class="spin"></div>'+
'<div class="st warn">'+t('connecting')+'</div>');
try{await fetch('/api/wifi',{method:'POST',body:JSON.stringify({ssid:n,pass:p})})}catch(e){}
var n2=0;
every(2000,async function(){n2++;await getStatus();
if(ST&&ST.wifi&&ST.wifi.connected){clearTimers();showWifi();return}
if(n2>=13){clearTimers();
h('<h1>'+t('fTitle')+'</h1><div class="okmark" style="background:#3a1d1d;color:var(--bad)">✗</div>'+
'<div class="st bad">'+t('connFail')+'</div>'+
'<button class="pri" onclick="showWifiPass(wifiPicked,wifiSec)">'+t('retry')+'</button>'+
'<button class="ghost" onclick="renderWifiList()">'+t('back')+'</button>')}})}
function wifiSkipAsk(){clearTimers();
h('<h1>'+t('fTitle')+'</h1><p style="color:var(--warn)">'+t('skipWarn')+'</p>'+
'<button class="sec" onclick="wifiSkipped=true;go(\'genset\')">'+t('skipYes')+'</button>'+
'<button class="pri" onclick="renderWifiList()">'+t('back')+'</button>')}

/* ---------- genset step ---------- */
function showGenset(){dots(4);
h(scn('gen')+'<h1>'+t('gTitle')+'</h1><p>'+t('gQ')+'</p><p style="font-size:14px">'+t('gNote')+'</p>'+
'<div class="big2"><button onclick="gensetYes()">'+t('yes')+'</button>'+
'<button class="sec" style="margin:0" onclick="gensetNo()">'+t('no')+'</button></div>')}
async function gensetNo(){gsChoice='disabled';
try{await fetch('/api/genset',{method:'POST',body:JSON.stringify(
{mode:'disabled',delay:3,ssid:'GENSET_ACTIVE'})})}catch(e){}
go('pin')}
function gensetYes(){clearTimers();
var rb=function(nm,id,val,lbl,chk){return '<div class="radio"><input type="radio" name="'+nm+'" id="'+id+'" value="'+val+'"'+(chk?' checked':'')+'>'+
'<label for="'+id+'" style="font-size:15px;color:var(--txt)">'+lbl+'</label></div>'};
h('<h1>'+t('gTitle')+'</h1>'+
'<label style="font-weight:700;color:var(--txt)">'+t('gAction')+'</label>'+
rb('ga','ga_off','off',t('gOff'),true)+rb('ga','ga_eco','eco',t('gEco'),false)+
'<label style="font-weight:700;color:var(--txt);display:block;margin-top:10px">'+t('gActionOff')+'</label>'+
rb('gao','gao_dis','disabled',t('gsDis'),true)+rb('gao','gao_on','on',t('gOn'))+
rb('gao','gao_off','off',t('gOff'))+rb('gao','gao_eco','eco',t('gEco'))+
'<label>'+t('gDelay')+'</label>'+
'<input id="gdel" type="number" min="0" max="3600" value="3" inputmode="numeric">'+
'<label class="radio" style="font-size:14px"><input type="checkbox" id="gecoon" style="width:auto;transform:scale(1.2)"> '+t('ecoOn')+'</label>'+
'<div class="st" id="gseen"></div>'+
'<button class="pri" onclick="gensetSave()">'+t('gSave')+'</button>'+
'<button class="ghost" onclick="showGenset()">'+t('back')+'</button>');
var chk=async function(){await getStatus();var e=$('gseen');if(!e)return;
var seen=ST&&ST.genset&&ST.genset.detected;
e.textContent=seen?t('gSeen'):t('gNotSeen');
e.className='st '+(seen?'ok':'')};
chk();every(3000,chk)}
async function gensetSave(){
gsChoice=$('ga_eco').checked?'eco':'off';
var om=document.querySelector('input[name="gao"]:checked').value;
try{await fetch('/api/genset',{method:'POST',body:JSON.stringify(
{mode:gsChoice,offMode:om,ecoOn:$('gecoon').checked,delay:Math.max(0,parseInt($('gdel').value)||0),ssid:'GENSET_ACTIVE'})})}catch(e){}
go('pin')}

/* ---------- domain (fleet; only via "Yes" on the last screen) ---------- */
function showDomain(){dots(6);
h(FLEETSC+'<h1>'+t('dmTitle')+'</h1><p>'+t('dmDesc')+'</p>'+
'<label>'+t('dmName')+'</label><input id="dm_name" maxlength="24" autocapitalize="off" placeholder="building1">'+
'<label>'+t('dmPin')+'</label><input id="dm_pin" type="tel" maxlength="4" inputmode="numeric" placeholder="0000">'+
'<div class="st bad" id="dm_st"></div>'+
'<button class="pri" id="dm_go" onclick="domainSave()">'+t('gSave')+'</button>'+
'<button class="ghost" onclick="go(\'done\')">'+t('back')+'</button>');
if(ST&&ST.domain)$('dm_name').value=ST.domain}
async function domainSave(){
var n=$('dm_name').value.trim().toLowerCase(),p=$('dm_pin').value.trim();
if(!n){go('done');return}
if(!/^[a-z0-9][a-z0-9-]{1,23}$/.test(n)||!/^[0-9]{4}$/.test(p)){
var e=$('dm_pin');e.style.borderColor='var(--bad)';return}
$('dm_go').disabled=true;$('dm_st').textContent='';
try{await fetch('/api/domain',{method:'POST',body:JSON.stringify({name:n,pin:p})})}catch(e){}
await getStatus();
// Only the server knows whether the PIN is right: wait for its answer while online.
for(var i=0;i<10&&ST&&ST.domainErr=='pending'&&ST.wifi&&ST.wifi.connected;i++){
await new Promise(function(f){setTimeout(f,1000)});await getStatus()}
if(cur!='domain'||!$('dm_go'))return;
var er=ST&&ST.domainErr;
if(er&&er!='pending'){$('dm_st').textContent=t(er=='locked'?'dmLocked':'dmBad');$('dm_go').disabled=false;return}
go('done')}

/* ---------- link PIN (optional; protects the personal link) ---------- */
function showLinkPin(){dots(5);
h(PINSC+'<h1>'+t('pnTitle')+'</h1><p>'+t('pnDesc')+'</p>'+
'<label>'+t('pnPin')+'</label><input id="pn_pin" type="tel" maxlength="4" inputmode="numeric" placeholder="0000">'+
'<button class="pri" onclick="linkPinSave()">'+t('next')+'</button>'+
'<button class="ghost" onclick="go(\'done\')">'+t('pnSkip')+'</button>')}
async function linkPinSave(){
var p=$('pn_pin').value.trim();
if(!p){go('done');return}
if(!/^[0-9]{4}$/.test(p)){var e=$('pn_pin');e.style.borderColor='var(--bad)';return}
try{await fetch('/api/linkpin',{method:'POST',body:JSON.stringify({pin:p})})}catch(e){}
go('done')}

/* ---------- done ---------- */
async function showDone(){dots(6);
try{await fetch('/api/init',{method:'POST'})}catch(e){}
await getStatus();
renderDoneCard();
// The claim can take a few more seconds after Wi-Fi came up; keep polling
// and swap the generic note for the real link the moment it exists.
if(!(ST&&ST.remote&&ST.remote.claimed)){var n=0;
every(3000,async function(){n++;await getStatus();
if(cur!='done')return;   // left for the fleet form while this was in flight
if(ST&&ST.remote&&ST.remote.claimed){clearTimers();renderDoneCard()}
else if(n>=30)clearTimers()})}}
function renderDoneCard(){
var dom=ST&&ST.domain?esc(ST.domain):'';
var row=function(name,ok,okTxt,noTxt){
return name+': <b'+(ok?'':' style="color:var(--mut)"')+'>'+(ok?okTxt:noTxt)+'</b><br>'};
var r=(ST&&ST.remote)||{};
var rlink=r.code?('https://er.my.to/r/'+r.code):'';   // always show the domain link
var linkPart=(r.claimed&&rlink)
?'<p style="margin-bottom:6px">'+t('dLink')+'</p>'+
 '<div class="linkrow"><input id="wlink" readonly value="'+rlink+'">'+
 '<button onclick="copyWLink()">'+t('copy')+'</button></div>'+
 '<p style="color:var(--bad);font-weight:800;font-size:15.5px;line-height:1.7;'+
 'background:rgba(248,113,113,.1);border:1px solid rgba(248,113,113,.4);'+
 'border-radius:12px;padding:12px;margin:4px 0 6px">'+t('dWarn')+'</p>'
:'<p>'+t('dNote')+'</p>';
h(scn('ac')+'<h1>'+t('dTitle')+'</h1><p class="sum" style="text-align:center">'+
row(t('dOn'),codeSet('on'),t('done'),t('skipped'))+
row(t('dOff'),codeSet('off'),t('done'),t('skipped'))+
row(t('dEco'),codeSet('eco'),t('done'),t('skipped'))+
row(t('dWifi'),ST&&ST.wifi&&ST.wifi.connected,t('connected'),t('skipped'))+
row(t('dGen'),gsChoice&&gsChoice!='disabled',t('enabled'),t('disabled'))+
'</p>'+linkPart+
'<p style="font-size:14px;margin:0">'+t(dom?'dmName':'flQ')+(dom?':':'')+'<button class="ghost" style="display:inline;width:auto;margin:0;font-size:14px" onclick="go(\'domain\')">'+(dom||t('yes'))+'</button></p>'+
'<button class="pri" style="background:#15803d" onclick="location.href=\'/\'">'+t('fin')+'</button>')}
function copyWLink(){var i=$('wlink');i.select();i.setSelectionRange(0,200);
try{navigator.clipboard.writeText(i.value).then(function(){},function(){document.execCommand('copy')})}
catch(e){document.execCommand('copy')}
var b=document.querySelector('.linkrow button');if(b)b.textContent=t('copied')}

/* ---------- boot ---------- */
(async function(){
var s='ar';try{s=localStorage.getItem('erl')||((navigator.language||'').slice(0,2)=='ko'?'ko':'ar')}catch(e){}
setLang(s,false);
await getStatus();
go('welcome')})();
</script></body></html>
)WIZ";
