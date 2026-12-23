const {execSync}=require('child_process'),WS=require('ws');const sh=c=>execSync(c,{encoding:'utf8'}),nap=t=>new Promise(r=>setTimeout(r,t));
const shot=n=>sh(`adb exec-out screencap -p > out/${n}.png`);
const focus=()=>sh('adb shell dumpsys window | grep -E mCurrentFocus || true').trim();
const tap=re=>{sh('adb shell uiautomator dump /sdcard/u.xml || true');const m=re.exec(sh('adb shell cat /sdcard/u.xml || true'));if(!m)return false;const b=/\[(\d+),(\d+)\]\[(\d+),(\d+)\]/.exec(m[0].slice(m[0].lastIndexOf('bounds=')));sh(`adb shell input tap ${(+b[1]+ +b[3])/2} ${(+b[2]+ +b[4])/2}`);return true};
const back=async()=>{for(let i=0;i<4&&!/uz\.evg/.test(focus());i++){sh('adb shell input keyevent BACK');await nap(1500)}};
(async()=>{
 const l=await (await fetch('http://127.0.0.1:9222/json')).json();const ws=new WS(l[0].webSocketDebuggerUrl);await new Promise(r=>ws.on('open',r));let id=0;const w={};
 ws.on('message',m=>{m=JSON.parse(m);if(w[m.id]){w[m.id](m);delete w[m.id]}});
 const ev=e=>new Promise((r,j)=>{w[++id]=m=>m.result&&m.result.exceptionDetails?j(new Error(JSON.stringify(m.result.exceptionDetails))):r(m.result.result.value);ws.send(JSON.stringify({id,method:'Runtime.evaluate',params:{expression:e,awaitPromise:true,returnByValue:true}}))});
 const set=(i,v)=>ev(`$('${i}').value=${JSON.stringify(v)};$('${i}').dispatchEvent(new Event('input'));$('${i}').dispatchEvent(new Event('change'))`);
 console.log('ua',await ev('navigator.userAgent'),'dark',await ev('Android.isDark()'));
 await set('I1','80');await set('cLen','120');await ev(`$('segZone').children[1].click()`);await nap(500);shot('1-light');
 sh('adb shell cmd uimode night yes');await nap(3000);console.log('тема после ночного режима:',await ev('document.documentElement.dataset.theme'),'I1',await ev('st.I1'));shot('2-dark');
 sh('adb shell cmd uimode night no');await nap(2000);console.log('тема обратно:',await ev('document.documentElement.dataset.theme'));
 await ev(`{showTab('motor');const c=document.createElement('canvas');c.width=900;c.height=600;const x=c.getContext('2d');x.fillStyle='#bbb';x.fillRect(0,0,900,600);x.fillStyle='#111';x.font='60px sans-serif';x.fillText('АИР132M4 11 кВт 380 В',80,300);Android.putPhoto('ptest1',c.toDataURL('image/jpeg').split(',')[1]);mf.photos=['ptest1'];applyMotor()}`);
 for(const[k,v]of Object.entries({m_object:'RCi02 №7, главный привод',m_motor:'АИР132M4',m_P:'11',m_w1:'1.52',m_w2:'1.53',m_w3:'1.52',m_iU:'300',m_iV:'280',m_iW:'310',m_r15:'150',m_r60:'240',m_temp:'30',m_months:'6',m_note:'Подшипники в норме, клеммник подтянут. Длинноеслово'+'о'.repeat(130)}))await set(k,v);
 shot('3-motor');
 await ev(`Android.sharePdf(JSON.stringify(motorReport(mf)),'motor.pdf',true)`);await nap(4000);console.log('PDF →',focus());shot('4-share');await back();
 await ev(`$('mSave').click()`);await ev(`Android.shareFile('zh.xlsx',XLS,makeXlsx(journalSheet(store.get('motors',[]))),false)`);await nap(3000);console.log('xlsx →',focus());await back();
 await ev(`Android.sharePdf(JSON.stringify(calcReport()),'rashod.pdf',false)`);await nap(3000);await back();
 await ev(`Android.sharePdf(JSON.stringify(journalReport(Array.from({length:70},(_,i)=>({...store.get('motors',[])[0],object:'Станок №'+i,note:''})))),'log.pdf',false)`);await nap(3000);await back();
 await ev(`window.bk='';Android.saveFile('backup.json','application/json',b64(dump()),cb(v=>window.bk=v))`);await nap(4000);console.log('save →',focus());shot('5-save');
 console.log('кнопка Save',tap(/text="SAVE"[^>]*bounds="[^"]+"/i));await nap(3000);console.log('сохранение:',await ev('window.bk'));console.log(sh('adb shell ls -la /sdcard/Download || true'));await back();
 await ev(`window.ph='';Android.pickPhoto(true,cb(v=>window.ph=v))`);await nap(8000);console.log('camera →',focus());shot('6-camera');
 for(let i=0;i<4&&tap(/text="(NEXT|Next|While using the app|WHILE USING THE APP)"[^>]*bounds="[^"]+"/);i++)await nap(2500);
 sh('adb shell input keyevent CAMERA');await nap(6000);shot('7-shot');console.log('кнопка Done',tap(/<node[^>]*(?:content-desc="(?:Done|OK)"|resource-id="[^"]*done_button")[^>]*bounds="[^"]+"/));await nap(5000);
 console.log('фото:',await ev('window.ph'),'размер',await ev(`window.ph?Android.getPhoto(window.ph).length:0`));await back();
 for(const i of[0,1]){await ev(`window.net='';Android.fetch(SOURCES[${i}].url,cb(v=>window.net=v))`);await nap(10000);console.log('тарифы',i,await ev(`JSON.stringify([window.net.length,window.net.slice(0,80),parseTariffs(window.net,'s')])`))}
 await ev(`setMotorView('log')`);await nap(500);shot('8-log');process.exit(0)
})().catch(e=>{console.error(e);process.exit(1)});
