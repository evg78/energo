/* Электрик+ — интерфейс */
'use strict';
const VERSION='3.0';
const $=id=>document.getElementById(id);
const $$=(q,f)=>document.querySelectorAll(q).forEach(f);
const APP=window.Android;
const fmt0=n=>Number.isFinite(n)?Math.round(n).toLocaleString('ru-RU'):'—';
const cm=v=>String(v).replace('.',',');
const esc=s=>String(s==null?'':s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const store={get(k,d){try{const v=localStorage.getItem(k);return v==null?d:JSON.parse(v)}catch(e){return d}},
  set(k,v){try{localStorage.setItem(k,JSON.stringify(v));return true}catch(e){toast('Память приложения переполнена — данные не сохранены');return false}}};
const iso=d=>d.getFullYear()+'-'+String(d.getMonth()+1).padStart(2,'0')+'-'+String(d.getDate()).padStart(2,'0');
const today=()=>iso(new Date());
const ruDate=s=>{const m=/^(\d{4})-(\d\d)-(\d\d)$/.exec(s||'');return m?m[3]+'.'+m[2]+'.'+m[1]:(s||'')};
const nowStr=()=>new Date().toLocaleString('ru-RU',{dateStyle:'short',timeStyle:'short'});
const stamp=()=>today().replace(/-/g,'');
const kv=(a,b,l)=>`<div class="kv"><span>${esc(a)}</span><b${l!=null?` style="color:var(--${['ok','warn','bad'][l]})"`:''}>${esc(b)}</b></div>`;
const seg=(id,v)=>$$('#'+id+' button',b=>b.classList.toggle('on',b.dataset.v===String(v)));
const chips=(id,v)=>$$('#'+id+' .chip',b=>b.classList.toggle('on',num(b.dataset.v)===num(v)));

function toast(m){const t=$('toast');t.textContent=m;t.classList.add('show');clearTimeout(t._h);t._h=setTimeout(()=>t.classList.remove('show'),2600)}
function openSheet(html){$('sheet').innerHTML=html;$('modal').classList.add('show');$('sheet').scrollTop=0}
function closeSheet(){$('modal').classList.remove('show')}
const CLOSE='<button class="btn ghost" onclick="closeSheet()">Закрыть</button>';
$('modal').onclick=e=>{if(e.target.id==='modal')closeSheet()};
window.onBack=()=>{
  if($('modal').classList.contains('show')){closeSheet();return true}
  if(settings.tab==='motor'&&motorView==='log'){setMotorView('form');return true}
  if(settings.tab!=='calc'){showTab('calc');return true}
  return false;
};
function ask(msg,ok='Да',no='Отмена'){return new Promise(res=>{
  openSheet(`<h3>${esc(msg)}</h3><div class="actions"><button class="btn ghost" id="askNo">${esc(no)}</button><button class="btn" id="askYes">${esc(ok)}</button></div>`);
  $('askNo').onclick=()=>{closeSheet();res(false)};$('askYes').onclick=()=>{closeSheet();res(true)}})}

/* ================== экспорт ================== */
let cbN=0;
const cb=fn=>{const n='_cb'+(++cbN);window[n]=v=>{delete window[n];fn(v)};return n};
const needApp=()=>APP?true:(toast('Работает только в приложении на телефоне'),false);
const b64=s=>{const b=new TextEncoder().encode(s);let r='';for(let i=0;i<b.length;i+=8192)r+=String.fromCharCode.apply(null,b.subarray(i,i+8192));return btoa(r)};
const saved=ok=>cb(v=>toast(v==='OK'?ok:v==='CANCEL'?'Отменено':'Ошибка: '+v.replace('ERROR:','')));
function reportText(r){
  let t=r.title+'\n'+(r.subtitle?r.subtitle+'\n':'');if(r.verdict)t+='\n▶ '+r.verdict.text+'\n';
  for(const s of r.sections){t+='\n— '+s.title+' —\n';for(const x of s.rows||[])t+=x[0]+': '+x[1]+'\n';if(s.text)t+=s.text+'\n'}
  return t.trim();
}
function exportMenu(r,fname){
  openSheet(`<h3>Отправить или сохранить</h3><div class="hint">${esc(r.title)}</div>
  <button class="opt" id="exTgPdf">✈ PDF в Telegram</button><button class="opt" id="exTgTxt">✈ Текстом в Telegram</button>
  <button class="opt" id="exSave">💾 Сохранить PDF на телефон</button><button class="opt" id="exShare">📤 PDF в другое приложение</button>
  <div class="actions">${CLOSE}</div>`);
  const j=JSON.stringify(r),f=fname+'.pdf',go=(id,fn)=>$(id).onclick=()=>{closeSheet();if(needApp())fn()};
  go('exTgPdf',()=>APP.sharePdf(j,f,true));go('exTgTxt',()=>APP.shareText(reportText(r),true));
  go('exShare',()=>APP.sharePdf(j,f,false));go('exSave',()=>APP.savePdf(j,f,saved('PDF сохранён')));
}
const XLS='application/vnd.openxmlformats-officedocument.spreadsheetml.sheet';
function xlsMenu(sheets,fname){
  openSheet(`<h3>Таблица Excel</h3><button class="opt" id="xTg">✈ Отправить в Telegram</button><button class="opt" id="xSave">💾 Сохранить на телефон</button><button class="opt" id="xShare">📤 В другое приложение</button><div class="actions">${CLOSE}</div>`);
  const go=(id,fn)=>$(id).onclick=()=>{closeSheet();if(needApp())fn(makeXlsx(sheets))},f=fname+'.xlsx';
  go('xTg',d=>APP.shareFile(f,XLS,d,true));go('xShare',d=>APP.shareFile(f,XLS,d,false));go('xSave',d=>APP.saveFile(f,XLS,d,saved('Файл сохранён')));
}

/* ================== тема, вкладки, настройки ================== */
let settings=Object.assign({theme:'auto',tab:'calc',size:'1'},store.get('settings',{}));
function applyTheme(){
  const sys=APP?APP.isDark():matchMedia('(prefers-color-scheme:dark)').matches,dark=settings.theme==='dark'||settings.theme==='auto'&&sys;
  document.documentElement.setAttribute('data-theme',dark?'dark':'light');
  $$('main,.sheet',e=>e.style.zoom=settings.size);
  if(APP)APP.setBars(dark);
}
window.onSysTheme=applyTheme;applyTheme();
const TITLES={calc:'Расход и кабель',motor:'Проверка двигателя',tools:'Инструменты'};
function showTab(t){settings.tab=t;store.set('settings',settings);
  $$('.tab',s=>s.classList.toggle('on',s.id==='tab-'+t));$$('nav button',b=>b.classList.toggle('on',b.dataset.tab===t));
  $('hTitle').textContent=TITLES[t];$('strip').hidden=t!=='calc';window.scrollTo(0,0);
  if(t==='motor'&&motorView==='log')renderLog()}
$$('nav button',b=>b.onclick=()=>showTab(b.dataset.tab));

function dump(){
  const motors=store.get('motors',[]),photos={};
  if(APP)for(const m of motors)for(const id of m.photos||[]){const d=APP.getPhoto(id);if(d)photos[id]=d}
  return JSON.stringify({app:'elektrik-plus',ver:3,date:nowStr(),state:store.get('state',{}),list:store.get('list',[]),motors,settings,photos});
}
function restore(txt){
  let d;try{d=JSON.parse(txt)}catch(e){}
  if(!d||d.app!=='elektrik-plus')return toast('Это не файл резервной копии');
  const mine=store.get('motors',[]),ids=new Set(mine.map(m=>m.id));let add=0,addL=0;
  for(const m of Array.isArray(d.motors)?d.motors:[])if(m&&typeof m.id==='string'&&/^\w+$/.test(m.id)&&!ids.has(m.id)){mine.push(m);add++}
  sortMotors(mine);if(!store.set('motors',mine))return;
  if(APP&&d.photos)for(const id in d.photos)if(/^\w+$/.test(id)&&!APP.getPhoto(id))APP.putPhoto(id,d.photos[id]);
  const lst=store.get('list',[]),key=x=>x.name+'|'+x.date,names=new Set(lst.map(key));
  for(const x of Array.isArray(d.list)?d.list:[])if(x&&!names.has(key(x))){lst.push(x);addL++}
  store.set('list',lst);closeSheet();toast('Добавлено: замеров — '+add+', потребителей — '+addL);fillObjects();if(motorView==='log')renderLog();
}
$('btnSettings').onclick=()=>{
  openSheet(`<h3>Настройки</h3><div class="sub">Тема оформления</div>
  <div class="seg" id="segTheme"><button data-v="auto">Как в системе</button><button data-v="light">Светлая</button><button data-v="dark">Тёмная</button></div>
  <div class="sub">Размер текста</div><div class="seg" id="segSize"><button data-v="1">Обычный</button><button data-v="1.15">Крупнее</button><button data-v="1.3">Крупный</button></div>
  <div class="sub" style="margin-top:18px">Резервная копия</div>
  <div class="hint" style="margin-top:2px">Журнал двигателей с фото и сохранённые потребители. Делайте копию перед сменой телефона или удалением приложения.</div>
  <button class="opt" id="bkSave">💾 Сохранить копию в файл</button><button class="opt" id="bkTg">✈ Отправить копию в Telegram</button><button class="opt" id="bkLoad">📂 Восстановить из файла</button>
  <div class="hint" style="margin-top:16px">Электрик+ · версия ${VERSION}</div><div class="actions">${CLOSE}</div>`);
  const opt=(id,k)=>{seg(id,settings[k]);$$('#'+id+' button',b=>b.onclick=()=>{settings[k]=b.dataset.v;store.set('settings',settings);applyTheme();seg(id,settings[k])})};
  opt('segTheme','theme');opt('segSize','size');
  const f='elektrik_backup_'+stamp()+'.json';
  $('bkSave').onclick=()=>needApp()&&APP.saveFile(f,'application/json',b64(dump()),saved('Копия сохранена'));
  $('bkTg').onclick=()=>needApp()&&APP.shareFile(f,'application/json',b64(dump()),true);
  $('bkLoad').onclick=()=>needApp()&&APP.openFile(cb(t=>{if(t==='CANCEL')return;if(t.startsWith('ERROR:'))return toast(t);restore(t)}));
};

/* ================== ВКЛАДКА 1 ================== */
const DEF={phase:3,U:'380',mode:'I',I1:'',I2:'',I3:'',pKw:'',pEff:'100',pLoad:'100',mA:'',mB:'',mH:'24',mK:'1',cos:'0.9',hours:'24',days:'30',start:'08:00',tariff:'1100',
  zone:0,kPeak:'1.5',kSemi:'0.667',kNight:'1',U1:'220',U3:'380',cMat:'cu',cLay:'air',cLen:'30',cDrop:'5',cTemp:'35',cN:'1'};
let st=Object.assign({},DEF,store.get('state',{}));
const FIELDS=['U','I1','I2','I3','pKw','pEff','pLoad','mA','mB','mH','mK','cos','hours','days','start','tariff','kPeak','kSemi','kNight','cLen','cDrop','cLay','cTemp','cN'];
const KEEP=['phase','mode','zone','cMat',...FIELDS];
let R={};

function applyCalc(){
  seg('segPhase',st.phase);seg('segMode',st.mode);seg('segZone',st.zone?1:0);seg('segMat',st.cMat);
  FIELDS.forEach(k=>{if(document.activeElement!==$(k))$(k).value=st[k]});
  const three=st.phase===3;
  for(const m of'IPM')$('box'+m).hidden=st.mode!==m;
  $('wL2').hidden=$('wL3').hidden=$('hintI').hidden=!three;$('boxZ').hidden=$('wStart').hidden=!st.zone;
  $('lblI1').textContent=three?'L1, А':'Ток, А';
  $('lblU').textContent=three?'Линейное напряжение (между фазами), В':'Напряжение, В';
  $('hintU').textContent=three?'Обычно 380–400 В (фаза–фаза).':'Обычно 220–230 В (фаза–ноль).';
  $('lblT').textContent=st.zone?'Базовый тариф, сум за кВт·ч':'Тариф, сум за кВт·ч';
  $('lblTemp').textContent=st.cLay==='ground'?'Температура земли, °C':'Температура воздуха, °C';
  chips('chipsCos',st.cos);chips('chipsDrop',st.cDrop);calc();
}
/* расчёт потребителя (текущего или сохранённого) */
function consumer(x){
  const s=Object.assign({},DEF,x),p=power(s),h=num(s.hours),d=num(s.days),pr=avgPrice(s);
  return{...p,h,d,price:pr,day:p.P*h,month:p.P*h*d};
}
function calc(){
  const r=consumer(st),U=num(st.U),bad=[];
  const cosv=num(st.cos);if(!(cosv>0&&cosv<=1))bad.push('cos φ должен быть от 0 до 1');
  if(!(r.h>=0&&r.h<=24))bad.push('часов в сутки — от 0 до 24');
  if(!(U>0))bad.push('укажите напряжение');
  $('warnI').textContent=bad.length?'⚠ Проверьте ввод: '+bad.join('; ')+'.':r.warn?'⚠ '+r.warn:'';
  $('rP').textContent=fmt(r.P,2);
  $('rS').textContent=Number.isFinite(r.S)?'Полная мощность '+fmt(r.S,2)+' кВА'+(st.mode!=='I'?' · ток ≈ '+fmt(r.Imax,1)+' А':'')+(st.zone?' · средняя цена '+fmt(r.price,0)+' сум/кВт·ч':''):'';
  const rows=[[st.zone?'1 час (в среднем)':'1 час',r.P],['Сутки ('+fmt(r.h,r.h%1?1:0)+' ч)',r.day],['Месяц ('+fmt(r.d,0)+' дн.)',r.month],['Год',r.month*12]];
  $('rT').innerHTML=rows.map(x=>`<tr><td>${x[0]}</td><td>${fmt(x[1],1)}</td><td class="money">${fmt0(x[1]*r.price)}</td></tr>`).join('');
  if(st.zone){
    const m=/^(\d+):(\d+)$/.exec(st.start)||[0,8,0],z=zoneHours(+m[1]+m[2]/60,r.h),t=num(st.tariff);
    $('zOut').innerHTML=[['Пик','peak','kPeak'],['Полупик','semi','kSemi'],['Ночь','night','kNight']].map(q=>kv(q[0]+' · '+fmt(z[q[1]],z[q[1]]%1?1:0)+' ч',fmt0(t*num(st[q[2]]))+' сум/кВт·ч')).join('');
  }
  /* кабель */
  const I=r.Imax,len=num(st.cLen)||0,drop=num(st.cDrop)||5,temp=num(st.cTemp),n=num(st.cN)||1;let c=null,html='';
  $('cI').textContent=I>0?`Расчётный ток ${fmt(I,1)} А${st.phase===3&&st.mode==='I'?' (наибольший по фазам)':''}.${st.mode==='M'?' По счётчику ток средний — для кабеля нужен максимальный, замерьте клещами.':''}`:'Введите нагрузку выше — сечение подберётся автоматически.';
  if(I>0&&U>0&&!bad.length){
    c=cable({I,U,phase:st.phase,cos:cosv,mat:st.cMat,lay:st.cLay,len,drop,temp,n});
    if(c.err)html=`<div class="verdict v2">${esc(c.err)}</div>`;
    else html=`<div class="verdict v0">${c.m>1?c.m+' кабеля по ':'Сечение '}${cm(c.S)} мм², ${st.cMat==='cu'?'медь':'алюминий'}<small>${esc(cableMark(c.S,st.cMat,st.phase,st.cLay,c.m))}</small></div>
      <div class="out">${kv('Автомат',c.In+' А')}${kv('По нагреву',cm(c.sCur)+' мм²')}${c.sDrop!=null?kv('По потере напряжения ≤ '+fmt(drop,1)+' %',cm(c.sDrop)+' мм²')+kv('Потеря на '+fmt(len,0)+' м',fmt(c.dU,2)+' % · '+fmt(c.dU*U/100,1)+' В'):''}${kv('Держит ток с поправками',fmt(c.iDop,0)+' А')}</div>
      ${c.byDrop?'<div class="hint">Сечение увеличено из-за длины линии.</div>':''}
      ${c.In>c.iDop?'<div class="warn">Автомат больше допустимого тока кабеля.</div>':''}
      ${st.cMat==='al'&&c.S<16?'<div class="warn">Алюминий тоньше 16 мм² для новых линий ПУЭ (7-е изд.) не допускает — берите медь.</div>':''}
      <div class="hint">Для двигателя автомат проверьте по пусковому току: Инструменты → «Двигатель: автомат, реле, кабель».</div>`;
  }
  $('cOut').innerHTML=html;
  $('strip').innerHTML=r.P>0?`<span><b>${fmt(r.P,1)}</b> кВт</span><span><b>${fmt0(r.P*r.price)}</b> сум/ч</span>${c&&!c.err?`<span><b>${c.m>1?c.m+'×':''}${cm(c.S)}</b> мм²</span><span><b>${c.In}</b> А</span>`:''}`:'<span>Введите нагрузку</span>';
  R={...r,rows,c,len,drop,temp,n};store.set('state',st);
}
$$('#segPhase button',b=>b.onclick=()=>{const p=+b.dataset.v;if(p===st.phase)return;st['U'+st.phase]=st.U;st.phase=p;st.U=st['U'+p]||(p===3?'380':'220');applyCalc()});
$$('#segMode button',b=>b.onclick=()=>{st.mode=b.dataset.v;applyCalc()});
$$('#segZone button',b=>b.onclick=()=>{st.zone=+b.dataset.v;applyCalc()});
$$('#segMat button',b=>b.onclick=()=>{st.cMat=b.dataset.v;applyCalc()});
FIELDS.forEach(k=>$(k).addEventListener(k==='cLay'?'change':'input',e=>{st[k]=e.target.value;if(k==='cos')chips('chipsCos',st.cos);if(k==='cDrop')chips('chipsDrop',st.cDrop);if(k==='cLay')return applyCalc();calc()}));
$$('#chipsCos .chip',c=>c.onclick=()=>{st.cos=c.dataset.v;applyCalc()});
$$('#chipsDrop .chip',c=>c.onclick=()=>{st.cDrop=c.dataset.v;applyCalc()});

function calcReport(){
  const lay={air:'открыто, в воздухе',ground:'в земле',pipe:'провода в трубе'}[st.cLay];
  const src=st.mode==='I'?['Ток',R.cur.map(x=>fmt(x,1)).join(' / ')+' А']:st.mode==='P'?['Мощность, КПД, загрузка',(st.pKw||0)+' кВт, '+st.pEff+' %, '+st.pLoad+' %']:['Счётчик',st.mA+' → '+st.mB+' за '+st.mH+' ч, коэф. '+st.mK];
  const r={title:'Расчёт потребления',subtitle:'Электрик+ · '+nowStr(),footer:'Электрик+ · расчёт потребления',sections:[
    {title:'Исходные данные',rows:[['Сеть',(st.phase===3?'3 фазы, ':'1 фаза, ')+st.U+' В'],src,['cos φ',st.cos],['Режим',st.hours+' ч/сут, '+st.days+' дн/мес'+(st.zone?', начало '+st.start:'')],
      ['Тариф',fmt0(num(st.tariff))+' сум/кВт·ч'+(st.zone?', по времени суток (в среднем '+fmt0(R.price)+')':'')]]},
    {title:'Потребление',rows:[['Активная мощность',fmt(R.P,2)+' кВт'],['Полная мощность',fmt(R.S,2)+' кВА'],...R.rows.map(x=>[x[0],fmt(x[1],1)+' кВт·ч — '+fmt0(x[1]*R.price)+' сум'])]}]};
  if(R.c&&!R.c.err)r.sections.push({title:'Кабель и защита',rows:[['Материал, прокладка',(st.cMat==='cu'?'медь':'алюминий')+', '+lay],['Длина, температура, кабелей рядом',fmt(R.len,0)+' м, '+fmt(R.temp,0)+' °C, '+R.n],
    ['Сечение',(R.c.m>1?R.c.m+' × ':'')+cm(R.c.S)+' мм² (держит '+fmt(R.c.iDop,0)+' А)'],['Марка (пример)',cableMark(R.c.S,st.cMat,st.phase,st.cLay,R.c.m)],['Автоматический выключатель',R.c.In+' А'],['Потеря напряжения',fmt(R.c.dU,2)+' % (допустимо '+fmt(R.drop,1)+' %)']]});
  return r;
}
$('btnCalcExp').onclick=()=>R.P>0?exportMenu(calcReport(),'rashod_'+stamp()):toast('Сначала введите нагрузку');

/* --- тариф из интернета --- */
const SOURCES=[{name:'buxgalter.uz',url:'https://buxgalter.uz/publish/doc/text203977_skolko_platyat_za_kommunalnye_uslugi_yuridicheskie_lica_v_uzbekistane_deystvuyushchie_tarify'},{name:'goldenpages.uz',url:'https://www.goldenpages.uz/electroenergy/'}];
const KNOWN=[{price:1100,label:'Предприятия и организации, группы I, II и IV — с 1 июня 2026 (постановление Кабмина № 243)',src:'Минэнерго Узбекистана'}];
const strip=s=>s.replace(/<(script|style)[\s\S]*?<\/\1>/gi,' ').replace(/<[^>]+>/g,' ').replace(/&nbsp;|&#160;/g,' ').replace(/&#?\w+;/g,' ').replace(/[\s\u00a0]+/g,' ').trim();
function parseTariffs(html,src){
  const out=[],tab=html.split(/<table[\s>]/i).slice(1).map(t=>t.split(/<\/table>/i)[0]).find(t=>/к\s*вт/i.test(strip(t)));
  if(!tab)return out;                                    // только первая таблица про кВт·ч: дальше идут прошлые годы, вода, тепло
  for(const tr of tab.split(/<tr[\s>]/i).slice(1)){
    const row=tr.split(/<\/tr>/i)[0],cells=row.split(/<\/t[dh]>/i).map(strip).filter(Boolean),all=cells.join(' ');
    if(!/групп|юрид|предприят|потребител/i.test(all)||/куб|газ|м3|м³|гкал/i.test(all))continue;
    let price=NaN;                                       // цена — в последней ячейке, где есть подходящее число
    for(const c of cells.slice().reverse()){const m=/(?:^|\s)(\d{1,2} \d{3}|\d{3,4})(?:[.,]\d+)?(?= ?(?:сум|сўм|$|\())/i.exec(c);if(m){price=+m[1].replace(' ','');break}}
    if(!(price>=200&&price<=5000))continue;
    const label=all.length>150?all.slice(0,150)+'…':all;
    if(!out.some(o=>o.label===label))out.push({price,label,src});if(out.length>=6)break;
  }
  return out;
}
$('btnTariff').onclick=()=>{
  const found=[];let left=SOURCES.length;
  const show=()=>{
    const all=[...KNOWN,...found];$('hintT').textContent='';
    openSheet(`<h3>Тарифы на электроэнергию</h3><div class="hint">${found.length?'Первая строка — официальный тариф, ниже — найденное на сайтах. Сайты могут отставать, сверьте с договором.':'Сайты сейчас недоступны, показан последний известный официальный тариф.'}</div>`+
      all.map((f,i)=>`<button class="opt" data-i="${i}"><b>${fmt0(f.price)} сум</b>${esc(f.label)}<br><small style="color:var(--mute)">${esc(f.src)}</small></button>`).join('')+`<div class="actions">${CLOSE}</div>`);
    $$('#sheet .opt',b=>b.onclick=()=>{const f=all[+b.dataset.i];st.tariff=String(f.price);closeSheet();applyCalc();$('hintT').textContent='Источник: '+f.src+'.'});
  };
  if(!APP)return show();
  $('hintT').textContent='Ищу актуальный тариф…';
  SOURCES.forEach(s=>APP.fetch(s.url,cb(t=>{if(!t.startsWith('ERROR:'))found.push(...parseTariffs(t,s.name));if(!--left)show()})));
};

/* --- сохранённые потребители --- */
let curName='';
$('btnSave').onclick=()=>{
  if(!(R.P>0))return toast('Сначала введите нагрузку');
  openSheet(`<h3>Сохранить потребителя</h3><label><span>Название</span><input id="saveName" value="${esc(curName)}" placeholder="Например: Станок №5"></label><div class="hint">Если такое название уже есть, запись обновится.</div>
  <div class="actions"><button class="btn ghost" onclick="closeSheet()">Отмена</button><button class="btn" id="saveOk">Сохранить</button></div>`);
  $('saveOk').onclick=()=>{
    const name=$('saveName').value.trim();if(!name)return toast('Введите название');
    const list=store.get('list',[]),rec={name,P:R.P,date:new Date().toLocaleDateString('ru-RU')},i=list.findIndex(x=>x.name===name);
    KEEP.forEach(k=>rec[k]=st[k]);if(i>=0)list[i]=rec;else list.unshift(rec);curName=name;
    if(store.set('list',list)){closeSheet();toast(i>=0?'Запись обновлена':'Сохранено')}
  };
};
$('btnList').onclick=showList;
function showList(){
  const list=store.get('list',[]),cs=list.map(consumer),sum=f=>cs.reduce((a,c)=>a+(f(c)||0),0);
  const tot=[sum(c=>c.P),sum(c=>c.day),sum(c=>c.month),sum(c=>c.month*c.price)];
  openSheet('<h3>Сохранённые потребители</h3>'+(list.length?`<div class="out">${kv('Общая мощность',fmt(tot[0],1)+' кВт')}${kv('За месяц',fmt0(tot[2])+' кВт·ч')}${kv('Стоимость за месяц',fmt0(tot[3])+' сум')}</div>
    <div class="hint">Каждый потребитель посчитан по своему режиму и тарифу.</div><div class="list">`+
    list.map((x,i)=>`<div class="item"><div data-i="${i}"><b>${esc(x.name)}</b><small>${fmt(cs[i].P,1)} кВт · ${fmt0(cs[i].month*cs[i].price)} сум/мес · ${esc(x.date)}</small></div><button class="x" data-del="${i}" aria-label="Удалить">✕</button></div>`).join('')+'</div>'
    :'<div class="hint">Пока пусто. Введите нагрузку и нажмите «Сохранить».</div>')+
    `<div class="actions">${CLOSE}${list.length?'<button class="btn ghost" id="lXls">📊 Excel</button><button class="btn" id="lExp">✈ Отправить</button>':''}</div>`);
  $$('#sheet .item>div',d=>d.onclick=()=>{const x=list[+d.dataset.i];KEEP.forEach(k=>st[k]=x[k]!=null?x[k]:DEF[k]);curName=x.name;closeSheet();applyCalc();toast('Загружено: '+x.name)});
  $$('#sheet .x',b=>b.onclick=async()=>{const i=+b.dataset.del;if(await ask('Удалить «'+list[i].name+'»?','Удалить')){list.splice(i,1);store.set('list',list)}showList()});
  if(!list.length)return;
  $('lExp').onclick=()=>exportMenu({title:'Потребители электроэнергии',subtitle:'Электрик+ · '+nowStr(),footer:'Электрик+',sections:[
    {title:'Мощность · за месяц · стоимость',rows:list.map((x,i)=>[x.name+' ('+x.date+')',fmt(cs[i].P,1)+' кВт · '+fmt0(cs[i].month)+' кВт·ч · '+fmt0(cs[i].month*cs[i].price)+' сум'])},
    {title:'Итого',rows:[['Мощность',fmt(tot[0],1)+' кВт'],['За сутки',fmt0(tot[1])+' кВт·ч'],['За месяц',fmt0(tot[2])+' кВт·ч — '+fmt0(tot[3])+' сум']]}]},'potrebiteli_'+stamp());
  const r2=v=>Math.round(v*100)/100;
  $('lXls').onclick=()=>xlsMenu([{name:'Потребители',cols:[32,12,8,9,12,10,10,14,14,16],rows:[['Потребитель','Дата','Фаз','U, В','Мощность, кВт','Ч/сутки','Дн/мес','кВт·ч за месяц','Цена, сум/кВт·ч','Стоимость, сум/мес'],
    ...list.map((x,i)=>[x.name,x.date,x.phase,num(x.U),r2(cs[i].P),cs[i].h,cs[i].d,r2(cs[i].month),r2(cs[i].price),Math.round(cs[i].month*cs[i].price)]),['ИТОГО','','','',r2(tot[0]),'','',r2(tot[2]),'',Math.round(tot[3])]]}],'potrebiteli_'+stamp());
}

/* ================== ВКЛАДКА 2: двигатель ================== */
const PASS=['inv','object','motor','P','U','conn'],MEAS=['w1','w2','w3','iU','iV','iW','iUV','iVW','iWU','r15','r60'];
const MF=['date',...PASS,'temp','who',...MEAS,'wRef','months','note'];
let mf=Object.assign({date:today(),U:'380',conn:'Y',wMode:'phase',mV:'1000',who:store.get('who','')},store.get('mdraft',{}));
let editId=mf._edit||null,motorView='form';
if(!editId&&!MEAS.some(k=>mf[k]))mf.date=today();      // старый черновик без замеров — дата сегодняшняя
const sortMotors=a=>a.sort((x,y)=>(y.date||'').localeCompare(x.date||'')||(y.created||0)-(x.created||0));
const mKey=m=>(m.inv||(m.object+'|'+(m.motor||''))).trim().toLowerCase();
const nextDate=m=>{const k=+m.months,p=/^(\d+)-(\d+)-(\d+)$/.exec(m.date||'');if(!k||!p)return'';
  const d=new Date(+p[1],+p[2]-1+k,1);d.setDate(Math.min(+p[3],new Date(d.getFullYear(),d.getMonth()+1,0).getDate()));return iso(d)};
function dueIds(){const seen=new Set(),out=new Set(),t=today();
  for(const m of store.get('motors',[])){const k=mKey(m);if(seen.has(k))continue;seen.add(k);const n=nextDate(m);if(n&&n<=t)out.add(m.id)}return out}
const mvRec=()=>{const u=num(mf.U)||380;return u<=1000?'Для двигателя до 1000 В — мегомметр 1000 В (для 380 В допускают и 500 В).':'Для двигателя выше 1000 В — мегомметр 2500 В.'};
const photoSrc=id=>'data:image/jpeg;base64,'+APP.getPhoto(id);

function applyMotor(){
  MF.forEach(k=>{const el=$('m_'+k);if(document.activeElement!==el)el.value=mf[k]==null?'':mf[k]});
  seg('segWmode',mf.wMode);chips('chipsMV',mf.mV);
  const nm=mf.wMode==='line'?['U–V','V–W','W–U']:['U','V','W'];
  nm.forEach((n,i)=>$('lw'+(i+1)).textContent=n+', Ом');$$('#chipsInf .chip',(c)=>c.textContent='∞ обрыв '+nm[+c.dataset.v[1]-1]);
  $('mEditing').innerHTML=editId?'✏ Вы меняете запись из журнала. <a href="#" id="mNew">Начать новый замер</a>':'';
  if($('mNew'))$('mNew').onclick=e=>{e.preventDefault();clearMotor()};
  $('mPhotos').innerHTML=APP?(mf.photos||[]).map(id=>`<div><img src="${photoSrc(id)}" data-id="${id}" alt="Фото"><button class="x" data-id="${id}" aria-label="Убрать фото">✕</button></div>`).join(''):'';
  $$('#mPhotos img',i=>i.onclick=()=>openSheet(`<img class="full" src="${i.src}" alt="Фото"><div class="actions">${CLOSE}</div>`));
  $$('#mPhotos .x',b=>b.onclick=()=>{mf.photos=mf.photos.filter(x=>x!==b.dataset.id);gcPhotos([b.dataset.id]);applyMotor()});
  calcMotor();
}
/* удалить файлы фото, на которые больше никто не ссылается */
function gcPhotos(ids){if(!APP)return;const used=new Set([...(mf.photos||[]),...store.get('motors',[]).flatMap(m=>m.photos||[])]);ids.forEach(i=>{if(!used.has(i))APP.delPhoto(i)})}
function calcMotor(){
  const r=evalMotor(mf);$('mvHint').textContent=mvRec();
  $$('#chipsInf .chip',c=>c.classList.toggle('on',num(mf[c.dataset.v])===Infinity));
  $('wOut').innerHTML=r.w?`<div class="out">${Number.isFinite(r.w.avg)?kv('Среднее',fmtS(r.w.avg)+' Ом')+kv('Разброс фаз',fmt(r.w.imb,2)+' %'):''}${r.w.ph?kv('Фазы U / V / W (расчёт)',r.w.ph.map(fmtS).join(' / ')+' Ом'):''}${r.w.k!==1&&Number.isFinite(r.w.r20)?kv('Приведено к 20 °C',fmtS(r.w.r20)+' Ом'):''}${r.w.dev!=null?kv('Отличие от эталона',fmt(r.w.dev,1)+' %'):''}</div><div class="verdict v${r.w.level}">${esc(r.w.text)}</div>`
    :`<div class="${r.hint?'warn':'hint'}">${esc(r.hint||'Норма: сопротивления фаз отличаются не более чем на 2 %.')}</div>`;
  $('iOut').innerHTML=r.i?`<div class="out">${kv('Наименьшее',fmtS(r.i.min)+' МОм')}${kv('Норма',r.i.norm>r.i.low?'≥ '+fmt(r.i.norm,1)+' МОм (минимум '+fmt(r.i.low,1)+')':'≥ '+fmt(r.i.norm,1)+' МОм')}${r.i.r20!=null?kv('Оценка при 20 °C',fmtS(r.i.r20)+' МОм'):''}${r.i.kabs!=null?kv('Kабс = R60/R15',fmt(r.i.kabs,2)):''}</div><div class="verdict v${r.i.level}">${esc(r.i.text)}</div>`:'';
  $('mVerdict').innerHTML=r.level<0?'<div class="hint" style="margin-top:0">Введите замер обмоток или изоляции.</div>':
    `<div class="verdict ${r.cls}" style="margin-top:0;font-size:18px">${r.title}<small>${[r.w&&r.w.text,r.i&&r.i.text,r.partial&&('Не хватает: '+r.partial)].filter(Boolean).map(esc).join('<br>')}</small></div>`;
  store.set('mdraft',{...mf,_edit:editId});
}
MF.forEach(k=>$('m_'+k).addEventListener('input',e=>{mf[k]=e.target.value;calcMotor()}));
$('m_object').addEventListener('change',()=>{        // знакомый объект — подставить паспорт
  const m=store.get('motors',[]).find(x=>x.object===mf.object);if(!m||editId)return;let n=0;
  PASS.concat('months').forEach(k=>{if(k!=='object'&&m[k]&&(!mf[k]||k==='U'||k==='conn')){mf[k]=m[k];n++}});if(n){applyMotor();toast('Данные двигателя взяты из журнала')}});
$$('#segWmode button',b=>b.onclick=()=>{mf.wMode=b.dataset.v;applyMotor()});
$$('#chipsMV .chip',c=>c.onclick=()=>{mf.mV=c.dataset.v;applyMotor()});
$$('#chipsInf .chip',c=>c.onclick=()=>{const k=c.dataset.v;mf[k]=num(mf[k])===Infinity?'':'∞';applyMotor()});
$$('#segMotor button',b=>b.onclick=()=>setMotorView(b.dataset.v));
const pick=cam=>needApp()&&APP.pickPhoto(cam,cb(v=>{if(v==='CANCEL')return;if(v.startsWith('ERROR:'))return toast('Фото: '+v.slice(6));mf.photos=[...(mf.photos||[]),v];applyMotor()}));
$('phCam').onclick=()=>pick(true);$('phGal').onclick=()=>pick(false);
function setMotorView(v){motorView=v;seg('segMotor',v);$('motorForm').hidden=v!=='form';$('motorLog').hidden=v!=='log';if(v==='log')renderLog();window.scrollTo(0,0)}
function clearMotor(from){
  const old=mf.photos||[];
  mf={date:today(),U:mf.U||'380',conn:mf.conn,wMode:mf.wMode,mV:mf.mV,who:store.get('who',mf.who||'')};
  if(from){PASS.concat('months').forEach(k=>mf[k]=from[k]);mf.wMode=from.wMode;mf.mV=from.mV;mf.wRef=from.wRef||'';
    if(!mf.wRef)for(const m of store.get('motors',[])){const w=mKey(m)===mKey(from)&&m.wMode===from.wMode&&evalMotor(m).w;if(w&&w.level===0){mf.wRef=String(+w.r20.toPrecision(4));break}}} // эталон — последний исправный замер
  editId=null;gcPhotos(old);applyMotor();
}
$('mClear').onclick=async()=>{if(await ask('Очистить форму замера?','Очистить'))clearMotor()};
$('mSave').onclick=()=>{
  const r=evalMotor(mf);
  if(!String(mf.object||'').trim())return toast('Укажите объект');
  if(r.hint)return toast(r.hint);
  if(r.level<0)return toast('Нет ни одного замера');
  const motors=store.get('motors',[]),rec={wMode:mf.wMode,mV:mf.mV,level:r.level,photos:mf.photos||[]};
  MF.forEach(k=>rec[k]=mf[k]==null?'':String(mf[k]).trim());
  const i=editId?motors.findIndex(x=>x.id===editId):-1,prev=motors.find(x=>x.id!==editId&&mKey(x)===mKey(rec)&&x.date<=rec.date);
  rec.id=editId||'m'+Date.now().toString(36)+Math.random().toString(36).slice(2,6);rec.created=i>=0?motors[i].created:Date.now();
  if(i>=0)motors[i]=rec;else motors.push(rec);
  if(!store.set('motors',sortMotors(motors)))return;
  store.set('who',rec.who);const was=editId;clearMotor();fillObjects();
  const p=prev&&evalMotor(prev);
  if(p&&p.i&&r.i&&r.i.min<p.i.min/3)openSheet(`<h3>Сохранено. Обратите внимание</h3><div class="verdict v1">Изоляция упала с ${fmtS(p.i.min)} до ${fmtS(r.i.min)} МОм<small>Предыдущий замер — ${ruDate(prev.date)}. Возможно увлажнение или загрязнение, повторите проверку раньше срока.</small></div><div class="actions">${CLOSE}</div>`);
  else toast(was?'Запись обновлена':'Сохранено в журнал');
};

function motorReport(m){
  const r=evalMotor(m),ln=m.wMode==='line',nm=ln?['U–V','V–W','W–U']:['U','V','W'],has=v=>!Number.isNaN(num(v)),nx=nextDate(m);
  const secs=[{title:'Объект',rows:[['Дата',ruDate(m.date)],['Объект',m.object||'—'],['Двигатель',m.motor||'—'],['Инв. №',m.inv||'—'],['Мощность, напряжение, схема',(m.P?m.P+' кВт':'—')+', '+(m.U?m.U+' В':'—')+', '+({Y:'звезда',D:'треугольник'}[m.conn]||'—')],
    ['Температура обмотки',m.temp?m.temp+' °C':'—'],['Проводил',m.who||'—'],...(nx?[['Следующая проверка',ruDate(nx)]]:[])]}];
  if(r.w)secs.push({title:'Сопротивление обмоток ('+(ln?'линейное':'фазное')+')',rows:[...r.w.vals.map((v,i)=>[nm[i],v===Infinity?'∞ (обрыв)':fmtS(v)+' Ом']),...(r.w.ph?[['Фазы U / V / W (расчёт)',r.w.ph.map(fmtS).join(' / ')+' Ом']]:[]),
    ...(Number.isFinite(r.w.imb)?[['Разброс фаз',fmt(r.w.imb,2)+' % (норма ≤ 2 %)']]:[]),...(r.w.k!==1&&Number.isFinite(r.w.r20)?[['Среднее при 20 °C',fmtS(r.w.r20)+' Ом']]:[]),...(r.w.dev!=null?[['Эталон, отличие',m.wRef+' Ом, '+fmt(r.w.dev,1)+' %']]:[]),['Вывод',r.w.text]]});
  if(r.i)secs.push({title:'Сопротивление изоляции (мегомметр '+m.mV+' В)',rows:[...[['U – корпус','iU'],['V – корпус','iV'],['W – корпус','iW'],['U – V','iUV'],['V – W','iVW'],['W – U','iWU']].filter(x=>has(m[x[1]])).map(x=>[x[0],fmtS(num(m[x[1]]))+' МОм']),
    ...(r.i.kabs!=null?[['R15 / R60 / Kабс',m.r15+' / '+m.r60+' МОм / '+fmt(r.i.kabs,2)]]:[]),['Норма','≥ '+fmt(r.i.norm,1)+' МОм'+(r.i.norm>r.i.low?', минимум '+fmt(r.i.low,1)+' МОм':'')],['Вывод',r.i.text]]});
  if(m.note)secs.push({title:'Примечание',rows:[],text:m.note});
  return{title:'Протокол проверки электродвигателя',subtitle:[m.object,m.motor,ruDate(m.date)].filter(Boolean).join(' · '),verdict:r.level>=0?{text:'Заключение: '+r.title+(r.partial?' ('+r.partial+')':''),level:r.cls==='vp'?3:r.level}:null,sections:secs,photos:m.photos||[],footer:'Электрик+ · протокол проверки двигателя'};
}
const fnameOf=m=>('dvigatel_'+(m.object||'')+'_'+(m.date||'')).replace(/[^\wа-яё\-]+/gi,'_').slice(0,60);
$('mExp').onclick=()=>evalMotor(mf).level<0?toast('Нет ни одного замера'):exportMenu(motorReport(mf),fnameOf(mf));

/* --- журнал --- */
function fillObjects(){
  const objs=[...new Set(store.get('motors',[]).map(m=>m.object).filter(Boolean))].sort((a,b)=>a.localeCompare(b,'ru',{numeric:true})),cur=$('logObj').value;
  $('objList').innerHTML=objs.map(o=>`<option value="${esc(o)}">`).join('');
  $('logObj').innerHTML='<option value="">Все объекты</option>'+objs.map(o=>`<option${o===cur?' selected':''}>${esc(o)}</option>`).join('');
}
function filtered(){
  const q=$('logQ').value.trim().toLowerCase(),o=$('logObj').value,l=$('logLvl').value,due=dueIds();
  return store.get('motors',[]).filter(m=>{if(o&&m.object!==o||q&&![m.object,m.motor,m.inv,m.note,m.who].join(' ').toLowerCase().includes(q))return false;
    if(!l)return true;if(l==='due')return due.has(m.id);const r=evalMotor(m);return l==='p'?r.cls==='vp':r.cls==='v'+l});
}
function renderLog(){
  fillObjects();const list=filtered(),all=store.get('motors',[]).length,due=dueIds();
  $('logDue').innerHTML=due.size?`<button class="verdict v1" style="width:100%;border:0;text-align:left;margin:0 0 12px;font-family:inherit">⏰ Пора проверить двигателей: ${due.size}<small>Нажмите, чтобы показать</small></button>`:'';
  if(due.size)$('logDue').firstChild.onclick=()=>{$('logQ').value='';$('logObj').value='';$('logLvl').value='due';renderLog()};
  $('logCount').textContent=all?`Записей: ${list.length}${list.length!==all?' из '+all:''}`:'';
  $('logList').innerHTML=list.length?list.map(m=>{const r=evalMotor(m);return `<div class="item" data-id="${esc(m.id)}"><div><b>${due.has(m.id)?'⏰ ':''}${esc(m.object)}</b><small>${ruDate(m.date)}${m.motor?' · '+esc(m.motor):''}${r.i?' · '+fmtS(r.i.min)+' МОм':''}${r.w&&Number.isFinite(r.w.imb)?' · разброс '+fmt(r.w.imb,1)+' %':''}${(m.photos||[]).length?' · 📷':''}</small></div><span class="badge ${r.cls}">${r.badge}</span></div>`}).join('')
    :`<div class="hint" style="margin-top:0">${all?'Ничего не найдено — измените поиск или фильтр.':'Журнал пуст. Сделайте замер и нажмите «Сохранить в журнал».'}</div>`;
  $$('#logList .item',el=>el.onclick=()=>showRecord(el.dataset.id));
}
$('logQ').oninput=renderLog;$('logObj').onchange=$('logLvl').onchange=renderLog;

/* график изоляции по датам, логарифмическая шкала */
function trend(h){
  const p=h.map(m=>({d:m.date,v:(evalMotor(m).i||{}).min})).filter(x=>Number.isFinite(x.v)).map(x=>({...x,v:Math.max(x.v,.01),t:Date.parse(x.d)}));
  if(p.length<2)return'';
  const W=340,H=150,L=42,B=22,lg=Math.log10,lo=Math.floor(lg(Math.min(.5,...p.map(x=>x.v)))),hi=Math.max(lo+1,Math.ceil(lg(Math.max(...p.map(x=>x.v))))),t0=p[0].t,t1=p[p.length-1].t;
  const X=(x,i)=>L+(W-L-12)*(t1>t0?(x.t-t0)/(t1-t0):i/(p.length-1)),Y=v=>8+(H-B-8)*(1-(lg(v)-lo)/(hi-lo));let g='';
  for(let e=lo;e<=hi;e++)g+=`<line x1="${L}" x2="${W-6}" y1="${Y(10**e)}" y2="${Y(10**e)}" stroke="var(--line)"/><text x="${L-6}" y="${Y(10**e)+4}" text-anchor="end">${cm(+(10**e).toFixed(2))}</text>`;
  return `<div class="sub">Изоляция по датам, МОм</div><svg viewBox="0 0 ${W} ${H}" width="100%" role="img" aria-label="График сопротивления изоляции">${g}<line x1="${L}" x2="${W-6}" y1="${Y(.5)}" y2="${Y(.5)}" stroke="var(--bad)" stroke-dasharray="4 3"/>
  <polyline fill="none" stroke="var(--acc)" stroke-width="2" points="${p.map((x,i)=>X(x,i)+','+Y(x.v)).join(' ')}"/>${p.map((x,i)=>`<circle cx="${X(x,i)}" cy="${Y(x.v)}" r="4" fill="var(--acc)"/>`).join('')}<text x="${L}" y="${H-5}">${ruDate(p[0].d)}</text><text x="${W-6}" y="${H-5}" text-anchor="end">${ruDate(p[p.length-1].d)}</text></svg><div class="hint" style="margin-top:2px">Пунктир — минимум 0,5 МОм.</div>`;
}
function showRecord(id){
  const all=store.get('motors',[]),m=all.find(x=>x.id===id);if(!m)return;
  const rep=motorReport(m),r0=evalMotor(m),hist=all.filter(x=>mKey(x)===mKey(m)).sort((a,b)=>(a.date||'').localeCompare(b.date||'')),nx=nextDate(m);
  openSheet(`<h3>${esc(m.object)}</h3><div class="hint" style="margin-top:0">${esc(rep.subtitle)}${nx?' · следующая проверка '+ruDate(nx):''}</div>
    ${rep.verdict?`<div class="verdict ${r0.cls}">${esc(rep.verdict.text)}</div>`:''}
    <div class="actions"><button class="btn" id="rAgain">＋ Новый замер</button><button class="btn ghost" id="rExp">✈ Отправить / PDF</button></div>
    ${rep.sections.slice(1).map(s=>`<div class="sub">${esc(s.title)}</div><div class="out">${(s.rows||[]).map(x=>kv(x[0],x[1])).join('')}${s.text?`<div style="padding:8px 0">${esc(s.text)}</div>`:''}</div>`).join('')}
    ${APP&&(m.photos||[]).length?`<div class="photos">${m.photos.map(p=>`<img class="full" src="${photoSrc(p)}" alt="Фото">`).join('')}</div>`:''}
    ${trend(hist)}
    ${hist.length>1?`<div class="sub">История (${hist.length})</div><table><tr><th>Дата</th><th>МОм</th><th>Разброс</th><th></th></tr>${hist.slice().reverse().map(h=>{const r=evalMotor(h);return `<tr><td>${ruDate(h.date)}</td><td>${r.i?fmtS(r.i.min):'—'}</td><td>${r.w&&Number.isFinite(r.w.imb)?fmt(r.w.imb,1)+' %':'—'}</td><td><span class="badge ${r.cls}">${r.badge}</span></td></tr>`}).join('')}</table><div class="actions"><button class="btn ghost" id="rHist">✈ Отправить всю историю</button></div>`:''}
    <div class="actions"><button class="btn ghost" id="rEdit">✏ Изменить</button><button class="btn danger" id="rDel">Удалить</button></div><div class="actions">${CLOSE}</div>`);
  $('rExp').onclick=()=>exportMenu(rep,fnameOf(m));
  if($('rHist'))$('rHist').onclick=()=>exportMenu(journalReport(hist.slice().reverse(),'История: '+m.object),fnameOf({object:m.object,date:'istoriya'}));
  const guard=async()=>editId||!MEAS.some(k=>mf[k])||await ask('В форме есть несохранённый замер. Заменить его?','Заменить');
  $('rAgain').onclick=async()=>{if(!await guard())return;clearMotor(m);closeSheet();setMotorView('form')};
  $('rEdit').onclick=async()=>{if(!await guard())return;mf={...m,photos:[...(m.photos||[])]};editId=m.id;closeSheet();setMotorView('form');applyMotor()};
  $('rDel').onclick=async()=>{if(!await ask('Удалить запись «'+m.object+'» от '+ruDate(m.date)+'?','Удалить'))return;
    store.set('motors',store.get('motors',[]).filter(x=>x.id!==id));if(editId===id)clearMotor();gcPhotos(m.photos||[]);renderLog();toast('Удалено')};
}
function journalReport(list,title){
  return{title:title||'Журнал проверки электродвигателей',subtitle:'Электрик+ · '+nowStr()+' · записей: '+list.length,footer:'Электрик+ · журнал двигателей',sections:[{title:'Изоляция · разброс обмоток · заключение',keyWidth:.5,rows:list.map(m=>{const r=evalMotor(m);
    return[ruDate(m.date)+' · '+m.object+(m.motor?' · '+m.motor:'')+(m.inv?' (инв. '+m.inv+')':''),(r.i?fmtS(r.i.min)+' МОм':'изоляция —')+' · '+(r.w&&Number.isFinite(r.w.imb)?fmt(r.w.imb,1)+' %':r.w?'обрыв':'обмотки —')+' · '+r.badge+(m.note?' · '+m.note:'')]})}]};
}
function journalSheet(list){
  const n=v=>{const x=num(v);return Number.isNaN(x)?'':x===Infinity?'∞':x};
  return[{name:'Журнал двигателей',cols:[11,28,20,10,8,8,12,8,16,11,9,9,9,10,10,11,11,11,11,10,10,10,8,8,8,16,13,34],rows:[['Дата','Объект','Двигатель','Инв. №','P, кВт','U, В','Схема','t, °C','Проводил','Обмотки','R1, Ом','R2, Ом','R3, Ом','Разброс, %','Эталон, Ом','Мегомметр, В','U–корпус, МОм','V–корпус, МОм','W–корпус, МОм','U–V, МОм','V–W, МОм','W–U, МОм','R15','R60','Kабс','Заключение','След. проверка','Примечание'],
    ...list.map(m=>{const r=evalMotor(m),q=x=>Number.isFinite(x)?Math.round(x*100)/100:'';return[ruDate(m.date),m.object,m.motor,m.inv,n(m.P),n(m.U),{Y:'звезда',D:'треугольник'}[m.conn]||'',n(m.temp),m.who,m.wMode==='line'?'линейные':'фазные',n(m.w1),n(m.w2),n(m.w3),r.w?q(r.w.imb):'',n(m.wRef),n(m.mV),n(m.iU),n(m.iV),n(m.iW),n(m.iUV),n(m.iVW),n(m.iWU),n(m.r15),n(m.r60),r.i&&r.i.kabs!=null?q(r.i.kabs):'',r.badge,ruDate(nextDate(m)),m.note]})]}];
}
const withList=f=>()=>{const l=filtered();l.length?f(l):toast('Нет записей')};
$('logExp').onclick=withList(l=>exportMenu(journalReport(l),'zhurnal_dvigateley_'+stamp()));
$('logXls').onclick=withList(l=>xlsMenu(journalSheet(l),'zhurnal_dvigateley_'+stamp()));

/* ================== ВКЛАДКА 3: инструменты ================== */
const CuAl=[['cu','Медь'],['al','Алюминий']],LAY=[['air','В воздухе, на лотке'],['ground','В земле'],['pipe','Провода в трубе']],PH=[['3','3 фазы 380 В'],['1','1 фаза 220 В']],SEC=SECT.map(s=>[String(s),cm(s)]);
const COL=['чёрный','коричневый','красный','оранжевый','жёлтый','зелёный','синий','фиолетовый','серый','белый','золотой','серебряный'].map((c,i)=>[String(i),c]);
const rOhm=r=>r>=1e6?fmtS(r/1e6)+' МОм':r>=1e3?fmtS(r/1e3)+' кОм':fmtS(r)+' Ом';
const F=(k,l,v='',o)=>({k,l,v,o});
/* calc получает числа (или строку для списков) и возвращает {rows:[[имя,значение,уровень?]], v:{level,text}} или строку-подсказку */
const TOOLS=[
{c:'Двигатели',i:'⚙',id:'sel',n:'Двигатель: автомат, реле, кабель',f:[F('P','P на валу, кВт'),F('U','U, В','380'),F('cos','cos φ','0.85'),F('eta','КПД, %','90'),F('k','Iпуск/Iном','7'),F('mat','Кабель','cu',CuAl)],h:'cos φ, КПД и кратность пускового тока — с шильдика. Автомат D или C выбран так, чтобы не выбивало при прямом пуске.',
 t:v=>{if(!(v.P>0&&v.U>0&&v.cos>0&&v.cos<=1&&v.eta>0&&v.eta<=100&&v.k>=1))return'Введите данные с шильдика';const r=motorSelect({...v,eta:v.eta/100});
  return{rows:[['Номинальный ток',fmt(r.I,1)+' А'],['Пусковой ток','≈ '+fmt0(r.Ip)+' А'],['Берёт из сети',fmt(r.Pin,2)+' кВт'],['Автомат D',r.D?r.D+' А':'больше 630 А'],['или автомат C',r.C?r.C+' А':'больше 630 А'],['Тепловое реле: уставка',fmt(r.I,1)+' А'],['Контактор AC-3, не менее',r.cont?r.cont+' А':'—'],['Кабель под автомат D',r.cable.err?'—':cm(r.cable.S)+' мм²'],['Пуск звезда-треугольник','≈ '+fmt0(r.Ip/3)+' А']]}}},
{c:'Двигатели',i:'🌀',id:'spd',n:'Обороты, момент, частотник',f:[F('P','P, кВт'),F('n','Обороты с шильдика'),F('f2','Частота ПЧ, Гц','50')],h:'Для сети 50 Гц и двигателя 380 В. Ниже 25–30 Гц при полном моменте нужен отдельный вентилятор обдува.',
 t:v=>{if(!(v.n>0))return'Введите обороты с шильдика';const r=motorSpeed(v);if(!r)return'Обороты должны быть меньше 3000';
  return{rows:[['Число полюсов',String(r.poles)],['Синхронная скорость',r.syn+' об/мин'],['Скольжение',fmt(r.slip,1)+' %'],...(v.P>0?[['Момент на валу',fmtS(r.M)+' Н·м']]:[]),...(r.n2?[['Обороты на '+cm(v.f2)+' Гц','≈ '+fmt0(r.n2)+' об/мин'],['Напряжение ПЧ (U/f)',fmt0(r.u2)+' В']]:[])]}}},
{c:'Двигатели',i:'🔌',id:'cap',n:'Конденсаторы: 3-фазный от 220 В',f:[F('P','P, кВт'),F('conn','Схема','D',[['D','Треугольник'],['Y','Звезда']]),F('cos','cos φ','0.85'),F('eta','КПД, %','85')],h:'Двигатель отдаст 50–70 % мощности. Рабочие конденсаторы — плёночные CBB60/CBB65 или МБГЧ от 450 В~. Пусковые отключать сразу после разгона. После отключения конденсаторы остаются под напряжением — разрядить.',
 t:v=>{if(!(v.P>0&&v.cos>0&&v.eta>0))return'Введите мощность';const I=v.P*1000/(Math.sqrt(3)*220*v.cos*v.eta/100),C=(v.conn==='D'?4800:2800)*I/220;return{rows:[['Ток двигателя','≈ '+fmt(I,1)+' А'],['Рабочий',fmt0(C)+' мкФ'],['Пусковой, дополнительно',fmt0(C*1.5)+'–'+fmt0(C*2.5)+' мкФ']]}}},
{c:'Кабель и защита',i:'🧵',id:'max',n:'Что выдержит кабель',f:[F('S','Сечение, мм²','2.5',SEC),F('mat','Материал','cu',CuAl),F('lay','Прокладка','air',LAY),F('ph','Сеть','1',PH),F('temp','Температура, °C','35'),F('n','Кабелей рядом','1'),F('cos','cos φ','0.95')],h:'По ПУЭ с поправками на температуру и соседние кабели.',
 t:v=>{const a=ampacity(SECT.indexOf(+v.S),{mat:v.mat,lay:v.lay,phase:+v.ph,temp:v.temp,n:v.n});if(!(a>0))return'Для такого сечения данных нет';const b=BRK.filter(x=>x<=a).pop(),k=v.ph==='3'?Math.sqrt(3)*380:220;
  return{rows:[['Допустимый ток',fmt(a,0)+' А'],['Автомат, не более',b?b+' А':'—'],...(b&&v.cos>0?[['Нагрузка при этом автомате','до '+fmt(k*b*v.cos/1000,1)+' кВт']]:[])]}}},
{c:'Кабель и защита',i:'📐',id:'drop',n:'Потеря напряжения в линии',f:[F('I','Ток, А'),F('L','Длина, м'),F('S','Сечение, мм²','2.5',SEC),F('mat','Материал','cu',CuAl),F('ph','Сеть','3',PH),F('cos','cos φ','0.85')],
 t:v=>{if(!(v.I>0&&v.L>0&&v.cos>0&&v.cos<=1))return'Введите ток и длину';const ph=+v.ph,U=ph===3?380:220,p=dropPct(v.I,v.L,+v.S,v.mat,ph,U,v.cos);
  return{rows:[['Потеря',fmt(p,2)+' % · '+fmt(p*U/100,1)+' В',p<=2.5?0:p<=5?1:2],['Напряжение в конце',fmt(U*(1-p/100),0)+' В'],['Греет линию',fmt((ph===3?3:2)*v.I*v.I*RHO[v.mat]*v.L/v.S/1000,2)+' кВт']]}}},
{c:'Кабель и защита',i:'💥',id:'kz',n:'Ток КЗ: сработает ли автомат',f:[F('kva','Трансформатор, кВА','400',Object.keys(ZT.yy).map(k=>[k,k])),F('conn','Схема обмоток','yy',[['yy','Y/Yн'],['dy','Δ/Yн']]),F('L','Длина линии, м'),F('S','Сечение, мм²','2.5',SEC),F('mat','Материал','cu',CuAl),F('In','Автомат, А','16',BRK.map(b=>[String(b),String(b)])),F('ch','Тип','C',[['B','B'],['C','C'],['D','D']])],h:'Однофазное замыкание в конце линии от шин трансформатора, ноль того же сечения. Оценка; точный ответ даёт замер петли фаза–ноль.',
 t:v=>{if(!(v.L>0))return'Введите длину линии';const r=shortCircuit({...v,S:+v.S,In:+v.In});
  return{rows:[['Ток КЗ в конце линии','≈ '+fmt0(r.Ik)+' А'],['Нужно для мгновенного отключения',fmt0(r.up)+' А'],['Наибольшая длина линии','≈ '+fmt0(r.Lmax)+' м']],v:{level:r.level,text:['Автомат отключит мгновенно','Мгновенное отключение не гарантировано — увеличьте сечение или возьмите тип B/C','Автомат не отключит КЗ мгновенно — линия опасна'][r.level]}}}},
{c:'Расчёты',i:'🔢',id:'ohm',n:'Закон Ома и мощность',f:[F('U','U, В'),F('I','I, А'),F('R','R, Ом'),F('P','P, Вт')],h:'Введите любые две величины. Для постоянного тока и активной нагрузки.',
 t:v=>{let{U,I,R,P}=v;const h=[U,I,R,P].map(x=>x>0),n=h.filter(Boolean).length;if(n!==2)return n<2?'Введите ещё '+(2-n===1?'одну величину':'две величины'):'Оставьте только две величины';
  if(h[0]&&h[1]){R=U/I;P=U*I}else if(h[0]&&h[2]){I=U/R;P=U*I}else if(h[0]&&h[3]){I=P/U;R=U/I}else if(h[1]&&h[2]){U=I*R;P=U*I}else if(h[1]&&h[3]){U=P/I;R=U/I}else{U=Math.sqrt(P*R);I=U/R}
  return{rows:[['U',fmtS(U)+' В'],['I',fmtS(I)+' А'],['R',rOhm(R)],['P',P>=1000?fmtS(P/1000)+' кВт':fmtS(P)+' Вт']]}}},
{c:'Расчёты',i:'🔥',id:'ten',n:'Нагреватели (ТЭН): проверка, Y/Δ',f:[F('P','P одного ТЭНа, Вт'),F('U','U номинальное, В','220'),F('R','R замеренное, Ом'),F('Ul','Сеть, В','380')],h:'Замер на холодном ТЭНе, отсоединённом от схемы. Мощности — для трёх одинаковых ТЭНов.',
 t:v=>{if(!(v.P>0&&v.U>0))return'Введите мощность и напряжение ТЭНа';const R=v.U*v.U/v.P,d=v.R>0?(v.R-R)/R*100:NaN,r={rows:[['Должно быть','≈ '+rOhm(R)]]};
  if(v.R===Infinity||Number.isFinite(d)){r.rows.push(['Отклонение',fmt(d,1)+' %']);r.v=d>30?{level:2,text:'Обрыв или подгоревшая спираль'}:d<-20?{level:2,text:'Сопротивление мало — замыкание витков'}:Math.abs(d)>10?{level:1,text:'Отклонение больше 10 % — сравните с соседними ТЭНами'}:{level:0,text:'ТЭН исправен; проверьте ещё изоляцию на корпус'}}
  if(v.Ul>0){const y=3*v.P*(v.Ul/Math.sqrt(3)/v.U)**2,D=3*v.P*(v.Ul/v.U)**2,over=v.Ul>v.U*1.1;r.rows.push(['Три ТЭНа звездой',fmt(y/1000,2)+' кВт · '+fmt(y/Math.sqrt(3)/v.Ul,1)+' А'],['Три ТЭНа треугольником',over?'нельзя: сгорят ('+v.Ul+' В на ТЭН)':fmt(D/1000,2)+' кВт · '+fmt(D/Math.sqrt(3)/v.Ul,1)+' А',over?2:null])}return r}},
{c:'Расчёты',i:'📉',id:'kvar',n:'Компенсация реактивной мощности',f:[F('P','P, кВт'),F('a','cos φ сейчас','0.75'),F('b','cos φ нужно','0.95')],
 t:v=>{if(!(v.P>0&&v.a>0&&v.a<=1&&v.b>0&&v.b<=1))return'Введите мощность и cos φ';const q=c=>Math.sqrt(1-c*c)/c,Q=v.P*(q(v.a)-q(v.b)),i=c=>v.P/c*1000/(Math.sqrt(3)*380);return{rows:[['Установка конденсаторов',Q>0?fmt(Q,1)+' квар':'не нужна'],['Полная мощность',fmt(v.P/v.a,1)+' → '+fmt(v.P/v.b,1)+' кВА'],['Ток при 380 В',fmt(i(v.a),0)+' → '+fmt(i(v.b),0)+' А']]}}},
{c:'Расчёты',i:'🔁',id:'unit',n:'Единицы и сечение по диаметру',f:[F('kw','кВт'),F('hp','л.с.'),F('kva','кВА'),F('cos','cos φ для кВА','0.8'),F('d','Диаметр жилы, мм'),F('w','Проволок в жиле','1')],h:'Заполните нужное поле. Для многопроволочной жилы — диаметр одной проволоки и их число.',
 t:v=>{const r=[];if(v.kw>0)r.push(['кВт → л.с.',fmtS(v.kw/.7355)+' л.с.']);if(v.hp>0)r.push(['л.с. → кВт',fmtS(v.hp*.7355)+' кВт']);if(v.kva>0&&v.cos>0)r.push(['кВА → кВт',fmtS(v.kva*v.cos)+' кВт'],['Ток при 380 В',fmt(v.kva*1000/(Math.sqrt(3)*380),1)+' А']);if(v.d>0)r.push(['Сечение жилы',fmt(Math.PI*v.d*v.d/4*(v.w>=1?v.w:1),2)+' мм²']);return r.length?{rows:r}:'Введите значение'}},
{c:'КИП и датчики',i:'📟',id:'ma',n:'Сигнал 4–20 мА / 0–10 В',f:[F('t','Сигнал','4-20',[['4-20','4–20 мА'],['0-20','0–20 мА'],['0-10','0–10 В'],['2-10','2–10 В']]),F('lo','Шкала от','0'),F('hi','Шкала до','100'),F('x','Измерен сигнал'),F('y','или значение')],h:'Введите сигнал, чтобы узнать величину, либо значение, чтобы узнать, какой должен быть сигнал.',
 t:v=>{const[a,b]=v.t.split('-').map(Number),u=v.t.endsWith('20')?' мА':' В',r=[];if(!(Number.isFinite(v.lo)&&Number.isFinite(v.hi)&&v.lo!==v.hi))return'Введите шкалу датчика';let w=null;
  if(Number.isFinite(v.x)){r.push(['Значение',fmtS(scale(v.x,a,b,v.lo,v.hi))],['Процент шкалы',fmt(scale(v.x,a,b,0,100),1)+' %']);if(v.t==='4-20')w=v.x<3.6?{level:2,text:'Меньше 3,6 мА — обрыв или авария датчика'}:v.x>21?{level:2,text:'Больше 21 мА — авария датчика или замыкание'}:v.x<4||v.x>20?{level:1,text:'Сигнал за пределами шкалы'}:null}
  if(Number.isFinite(v.y))r.push(['Должен быть сигнал',fmt(scale(v.y,v.lo,v.hi,a,b),2)+u]);return r.length?{rows:r,v:w}:'Введите сигнал или значение'}},
{c:'КИП и датчики',i:'🌡',id:'rtd',n:'Термосопротивление Pt100 / 50М',f:[F('t','Тип','Pt100',['Pt100','Pt500','Pt1000','M50','M100'].map(x=>[x,x[0]==='M'?x.slice(1)+'М':x])),F('R','Измерено, Ом'),F('T','или температура, °C')],h:'При двухпроводном подключении вычтите сопротивление проводов.',
 t:v=>{const r=[];if(v.R===Infinity)return{rows:[['Датчик','обрыв',2]]};if(v.R>0){const t=rtdT(v.t,v.R);r.push(['Температура',Number.isFinite(t)?fmt(t,1)+' °C':'вне диапазона датчика',Number.isFinite(t)?null:2])}if(Number.isFinite(v.T))r.push(['Должно быть',fmt(rtdR(v.t,v.T),2)+' Ом']);return r.length?{rows:r}:'Введите сопротивление или температуру'}},
{c:'КИП и датчики',i:'🔥',id:'tc',n:'Термопара K (ХА), J (ЖК), L (ХК)',f:[F('t','Тип','K',[['K','K (ХА)'],['J','J (ЖК)'],['L','L (ХК)']]),F('m','Измерено, мВ'),F('c','t на клеммах, °C','25'),F('T','или температура, °C')],h:'Погрешность расчёта около 1 °C.',
 t:v=>{const r=[],e0=tcMv(v.t,v.c);if(!Number.isFinite(e0))return'Введите температуру клемм (0 °C и выше)';if(Number.isFinite(v.m)){const t=tcT(v.t,v.m+e0);r.push(['Температура',Number.isFinite(t)?fmt(t,0)+' °C':'вне диапазона или перепутана полярность'])}if(Number.isFinite(v.T)){const e=tcMv(v.t,v.T);r.push(['Должно быть',Number.isFinite(e)?fmt(e-e0,2)+' мВ':'вне диапазона'])}return r.length?{rows:r}:'Введите милливольты или температуру'}},
{c:'КИП и датчики',i:'🎨',id:'res',n:'Резистор по цветным полосам',f:[F('n','Полос','4',[['4','4'],['5','5']]),F('a','1-я','4',COL.slice(0,10)),F('b','2-я','7',COL.slice(0,10)),F('c','3-я (только для 5)','0',COL.slice(0,10)),F('m','Множитель','2',COL),F('t','Допуск','10',COL)],
 t:v=>{const r=resistor([...(v.n==='5'?[v.a,v.b,v.c]:[v.a,v.b]),v.m,v.t].map(Number));return{rows:[['Сопротивление',rOhm(r.R)],['Допуск',r.tol==null?'—':'±'+cm(r.tol)+' %']]}}}
];
let tv=store.get('tools',{});
const val=(t,f)=>(tv[t.id]||{})[f.k]!=null?tv[t.id][f.k]:f.v;
function runTool(t){const v={};t.f.forEach(f=>v[f.k]=f.o?val(t,f):num(val(t,f)));return t.t(v)}
function paintTool(t){
  const r=runTool(t);$('to_'+t.id).innerHTML=typeof r==='string'?`<div class="kv"><span>${esc(r)}</span></div>`:r.rows.map(x=>kv(x[0],x[1],x[2])).join('');
  $('tv_'+t.id).innerHTML=r.v?`<div class="verdict v${r.v.level}">${esc(r.v.text)}</div>`:'';
}
$('tools').innerHTML=[...new Set(TOOLS.map(t=>t.c))].map(c=>`<div class="group"><div class="cat">${c}</div>`+TOOLS.filter(t=>t.c===c).map(t=>`<details class="tool" id="t_${t.id}"><summary>${t.i} ${esc(t.n)}</summary><div class="body"><div class="row w" style="margin-top:0">${
  t.f.map(f=>`<label><span>${esc(f.l)}</span>${f.o?`<select data-k="${f.k}">${f.o.map(o=>`<option value="${o[0]}"${o[0]===String(val(t,f))?' selected':''}>${esc(o[1])}</option>`).join('')}</select>`:`<input data-k="${f.k}" inputmode="${"lo hi y T".includes(f.k)?"text":"decimal"}" value="${esc(val(t,f))}">`}</label>`).join('')}</div>
  <div class="out" id="to_${t.id}"></div><div id="tv_${t.id}"></div>${t.h?`<div class="hint">${esc(t.h)}</div>`:''}<div class="actions"><button class="btn ghost" data-a="clr">Сбросить</button><button class="btn ghost" data-a="exp">✈ Отправить</button></div></div></details>`).join('')+'</div>').join('');
TOOLS.forEach(t=>{
  const el=$('t_'+t.id),inp=()=>el.querySelectorAll('[data-k]');
  inp().forEach(i=>i.addEventListener(i.tagName==='SELECT'?'change':'input',()=>{(tv[t.id]=tv[t.id]||{})[i.dataset.k]=i.value;store.set('tools',tv);paintTool(t)}));
  el.querySelector('[data-a=clr]').onclick=()=>{delete tv[t.id];store.set('tools',tv);inp().forEach(i=>i.value=t.f.find(f=>f.k===i.dataset.k).v);paintTool(t)};
  el.querySelector('[data-a=exp]').onclick=()=>{const r=runTool(t);if(typeof r==='string')return toast(r);
    exportMenu({title:t.n,subtitle:'Электрик+ · '+nowStr(),footer:'Электрик+',verdict:r.v,sections:[{title:'Дано',rows:t.f.filter(f=>val(t,f)!=='').map(f=>[f.l,f.o?(f.o.find(o=>o[0]===String(val(t,f)))||[])[1]:String(val(t,f))])},{title:'Результат',rows:r.rows.map(x=>x.slice(0,2))}]},'raschet_'+t.id+'_'+stamp())};
  paintTool(t);
});
$('toolQ').oninput=()=>{const q=$('toolQ').value.trim().toLowerCase(),hit=e=>!q||e.textContent.toLowerCase().includes(q);let n=0;
  $$('#tools .group',g=>{let k=0;g.querySelectorAll('.tool').forEach(d=>{const h=hit(d);d.hidden=!h;k+=h});g.hidden=!k;n+=k});const r=hit($('refBox'));$('refBox').hidden=$('refCat').hidden=!r;if(!n&&!r)toast('Ничего не найдено')};

/* ================== старт ================== */
applyCalc();applyMotor();fillObjects();setMotorView('form');showTab(TITLES[settings.tab]?settings.tab:'calc');
