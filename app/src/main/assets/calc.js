/* Электрик+ — расчётное ядро (без интерфейса, проверяется тестами tests/calc.test.js) */
(function(root){
'use strict';
const num=v=>{
  v=String(v==null?'':v).replace(/[\s\u00a0]/g,'').replace(',','.').toLowerCase();
  if(/^(∞|inf|infinity|ol|0l|обрыв)$/.test(v))return Infinity;
  v=v.replace(/^[>≥]/,'');if(!/^-?(\d+\.?\d*|\.\d+)$/.test(v))return NaN;
  return parseFloat(v);
};
const fmt=(n,d=1)=>n===Infinity?'∞':!Number.isFinite(n)?'—':n.toLocaleString('ru-RU',{minimumFractionDigits:d,maximumFractionDigits:d});
const fmtS=n=>!Number.isFinite(n)?fmt(n):Math.abs(n)>=100?fmt(n,0):Math.abs(n)>=10?fmt(n,1):Math.abs(n)>=1||n===0?fmt(n,2):fmt(n,3);

/* ---------- кабели: ПУЭ, табл. 1.3.4–1.3.7 ---------- */
const SECT=[1.5,2.5,4,6,10,16,25,35,50,70,95,120,150,185,240];
const N=null;
const T={
 cu:{air:{1:[19,27,38,50,70,90,115,140,175,215,260,300,350,405,N],3:[19,25,35,42,55,75,95,120,145,180,220,260,305,350,N]},
     ground:{1:[33,44,55,70,105,135,175,210,265,320,385,445,505,570,N],3:[27,38,49,60,90,115,150,180,225,275,330,385,435,500,N]},
     pipe:{1:[19,27,38,46,70,85,115,135,185,225,275,315,360,N,N],3:[17,25,35,42,60,80,100,125,170,210,255,290,330,N,N],
           4:[16,25,30,40,50,75,90,115,150,185,225,260,N,N,N],open:[23,30,41,50,80,100,140,170,215,270,330,385,440,510,605]}},
 al:{air:{1:[N,21,29,38,55,70,90,105,135,165,200,230,270,310,N],3:[N,19,27,32,42,60,75,90,110,140,170,200,235,270,N]},
     ground:{1:[N,34,42,55,80,105,135,160,205,245,295,340,390,440,N],3:[N,29,38,46,70,90,115,140,175,210,255,295,335,385,N]},
     pipe:{1:[N,20,28,36,50,60,85,100,140,175,215,245,275,N,N],3:[N,19,28,32,47,60,80,95,130,165,200,220,255,N,N],
           4:[N,19,23,30,39,55,70,85,120,140,175,200,N,N,N],open:[N,24,32,39,60,75,105,130,165,210,255,295,340,390,465]}}
};
const RHO={cu:0.0225,al:0.036}; // Ом·мм²/м при рабочей температуре жилы
const BRK=[6,10,16,20,25,32,40,50,63,80,100,125,160,200,250,315,400,500,630];
const AC3=[9,12,18,25,32,40,50,65,80,95,115,150,185,225,265,330,400,500,630];
/* рядом проложенные кабели: на лотке — МЭК 60364-5-52, в земле (100 мм) — ПУЭ 1.3.26 */
const GR={air:[1,.88,.82,.79,.76,.73],ground:[1,.90,.85,.80,.78,.75]};
const kTemp=(lay,t)=>{const b=lay==='ground'?15:25;if(!Number.isFinite(t))t=b;return t>=65?0:Math.sqrt((65-t)/(65-b))};
/* допустимый ток одного кабеля с учётом поправок */
function ampacity(i,{mat,lay,phase,temp,n}){
  n=Math.max(1,Math.round(n||1));const kt=kTemp(lay,temp);let b,k=1;
  if(lay==='pipe'){
    const w=(phase===3?3:2)*n;                       // нагруженных проводов в трубе
    if(w<=4)b=T[mat].pipe[w===2?1:w===3?3:4][i];
    else{b=T[mat].pipe.open[i];k=w<=6?.68:w<=9?.63:.60;if(i>12)b=N} // ПУЭ 1.3.10
  }else{
    b=T[mat][lay][phase===3?3:1][i];
    if(phase===3)k*=.92;                             // 4–5-жильный кабель, прим. к табл. 1.3.7
    k*=GR[lay][Math.min(n,6)-1];
  }
  return b==null?null:Math.floor(b*k*kt*10)/10;
}
function dropPct(I,L,S,mat,phase,U,cos){
  const sin=Math.sqrt(Math.max(0,1-cos*cos)),k=phase===3?Math.sqrt(3):2;
  return k*I*L*(RHO[mat]/S*cos+0.00008*sin)/U*100;
}
function cable(o){
  const {I,U,phase,cos,mat,lay,len,drop}=o,n=Math.max(1,Math.round(o.n||1));
  const In=o.In||BRK.find(b=>b>=I);
  if(!In)return{err:'Ток больше 630 А — нужен шинопровод или отдельный расчёт.'};
  for(let m=1;m<=4;m++){                             // m — число параллельных кабелей
    const amp=SECT.map((s,i)=>m>1&&s<50?null:ampacity(i,{mat,lay,phase,temp:o.temp,n:n*m}));
    const iCur=amp.findIndex(a=>a!=null&&a*m>=In);
    let iDrop=len>0&&drop>0?amp.findIndex((a,i)=>a!=null&&dropPct(I/m,len,SECT[i],mat,phase,U,cos)<=drop):amp.findIndex(a=>a!=null);
    if(iCur<0||iDrop<0)continue;
    const i=Math.max(iCur,iDrop),S=SECT[i];
    return{In,m,S,sCur:SECT[iCur],iDopCur:amp[iCur]*m,sDrop:len>0?SECT[iDrop]:null,iDop:amp[i]*m,dU:len>0?dropPct(I/m,len,S,mat,phase,U,cos):0,byDrop:iDrop>iCur};
  }
  return{In,err:'Подходящего сечения нет даже для 4 параллельных кабелей — уменьшите длину, смените материал или способ прокладки.'};
}
function cableMark(S,mat,phase,lay,m=1){
  const s=String(S).replace('.',','),cu=mat==='cu',pre=m>1?m+' × ':'';
  if(lay==='pipe')return pre+(cu?'ПуВ / ПуГВ':'АПВ')+` ${phase===3?5:3} проводов 1×${s}`;
  const t=lay==='ground'?(cu?'ВБШв':'АВБШв'):(cu?'ВВГнг(А)-LS':'АВВГнг(А)-LS');
  return pre+t+(phase===3?` 5×${s} (или 4×${s} без отдельного N)`:` 3×${s} (L-N-PE)`);
}

/* ---------- мощность ---------- */
/* mode I — по токам, P — по мощности, M — по счётчику */
function power(s){
  const three=s.phase===3,U=num(s.U),cos=num(s.cos);let P,S,cur,warn='',est=false;
  const kU=three?U*Math.sqrt(3)/1000:U/1000;
  if(s.mode==='P'){
    const eff=num(s.pEff),ld=num(s.pLoad);
    P=(num(s.pKw)||0)*(Number.isFinite(ld)?ld:100)/100/((Number.isFinite(eff)?eff:100)/100);
  }else if(s.mode==='M'){
    const a=num(s.mA),b=num(s.mB),h=num(s.mH),k=num(s.mK);est=true;
    P=Number.isFinite(a)&&Number.isFinite(b)&&h>0?(b-a)*(Number.isFinite(k)?k:1)/h:0;
    if(P<0){P=0;warn='Конечное показание меньше начального.'}
  }
  if(s.mode==='P'||s.mode==='M'){S=P/cos;const i=S/kU;cur=three?[i,i,i]:[i]}
  else{
    const i1=num(s.I1)||0;
    cur=three?[i1,s.I2===''||s.I2==null?i1:num(s.I2)||0,s.I3===''||s.I3==null?i1:num(s.I3)||0]:[i1];
    S=(three?U/Math.sqrt(3):U)*cur.reduce((a,b)=>a+b,0)/1000;P=S*cos;
    if(three){const avg=(cur[0]+cur[1]+cur[2])/3,d=Math.max(...cur)-Math.min(...cur);
      if(avg>0&&d/avg>.15)warn='Перекос токов по фазам '+fmt(d/avg*100,0)+' % — проверьте нагрузку и сеть.'}
  }
  return{P,S,cur,Imax:Math.max(...cur),warn,est};
}
/* ---------- зонный тариф: группа I, Узбекистан ---------- */
const ZONES={peak:[[6,9],[17,22]],semi:[[9,17]],night:[[22,24],[0,6]]};
function zoneHours(start,h){
  const r={peak:0,semi:0,night:0};h=Math.max(0,Math.min(24,h||0));start=((start||0)%24+24)%24;
  const parts=start+h<=24?[[start,start+h]]:[[start,24],[0,start+h-24]];
  for(const z in ZONES)for(const[a,b]of ZONES[z])for(const[c,d]of parts)r[z]+=Math.max(0,Math.min(b,d)-Math.max(a,c));
  return r;
}
/* средняя цена кВт·ч */
function avgPrice(s){
  const t=num(s.tariff);if(!s.zone)return t;
  const h=Math.min(24,num(s.hours)),m=/^(\d\d?):(\d\d)$/.exec(s.start||'08:00'),st=m?+m[1]+m[2]/60:8,z=zoneHours(st,h);
  return h>0?t*(z.peak*num(s.kPeak)+z.semi*num(s.kSemi)+z.night*num(s.kNight))/h:NaN;
}

/* ---------- проверка двигателя ---------- */
const LV=['ГОДЕН','ТРЕБУЕТ ВНИМАНИЯ','НЕ ГОДЕН'];
/* фазные сопротивления из линейных (UV, VW, WU) */
function lineToPhase(uv,vw,wu,conn){
  const a=(uv+wu-vw)/2,b=(uv+vw-wu)/2,c=(vw+wu-uv)/2;
  if(!(a>0&&b>0&&c>0))return null;
  return conn==='D'?[a+b+a*b/c,b+c+b*c/a,c+a+c*a/b]:[a,b,c];
}
function evalMotor(m){
  const res={w:null,i:null,level:-1,partial:'',hint:''};
  const w=[m.w1,m.w2,m.w3].map(num),t=num(m.temp),cnt=w.filter(v=>!Number.isNaN(v)).length,line=m.wMode==='line';
  if(cnt&&cnt<3)res.hint='Введите все три сопротивления обмоток — по двум вывод сделать нельзя.';
  if(cnt===3){
    const k=Number.isFinite(t)&&t>-50?255/(235+t):1,r={k,vals:w,ph:null,dev:null,imb:NaN,avg:NaN,r20:NaN,level:0,text:''};
    if(w.some(v=>v===Infinity)){
      r.level=2;const inf=w.map((v,i)=>v===Infinity?i:-1).filter(i=>i>=0);
      const nm=line?(inf.length===2&&m.conn!=='D'?['V','W','U'][({'01':0,'12':1,'02':2})[inf.join('')]]:null):inf.map(i=>'UVW'[i]).join(', ');
      r.text='Обрыв обмотки'+(nm?': фаза '+nm:'');
    }else if(Math.min(...w)<=0){r.level=2;r.text='Нулевое сопротивление — замыкание в обмотке'}
    else{
      let v=w;
      if(line&&(m.conn==='Y'||m.conn==='D')){r.ph=lineToPhase(...w,m.conn);if(r.ph)v=r.ph}
      const mx=Math.max(...v),mn=Math.min(...v),avg=v.reduce((a,b)=>a+b)/3;
      r.imb=(mx-mn)/avg*100;r.avg=w.reduce((a,b)=>a+b)/3;r.r20=r.avg*k;
      if(line&&(m.conn==='Y'||m.conn==='D')&&!r.ph){r.level=2;r.text='Значения несовместимы между собой — обрыв, замыкание или ошибка замера'}
      else if(mx/mn>3){r.level=2;r.text='Резкое расхождение фаз — обрыв параллельной ветви или замыкание'}
      else if(r.imb>5){r.level=2;r.text='Разброс '+fmt(r.imb,1)+' % — вероятно межвитковое замыкание'}
      else if(r.imb>2){r.level=1;r.text='Разброс '+fmt(r.imb,1)+' % — выше нормы 2 %, проверьте контакты и повторите замер'}
      else r.text='Обмотки симметричны (разброс '+fmt(r.imb,1)+' %)';
      const ref=num(m.wRef);
      if(Number.isFinite(ref)&&ref>0){r.dev=(r.r20-ref)/ref*100;
        if(Math.abs(r.dev)>5&&r.level<1){r.level=1;r.text+='; отличие от эталона '+fmt(r.dev,1)+' %'}}
    }
    res.w=r;
  }
  const pg=[m.iU,m.iV,m.iW].map(num).filter(v=>!Number.isNaN(v)),pp=[m.iUV,m.iVW,m.iWU].map(num).filter(v=>!Number.isNaN(v));
  if(pg.length||pp.length){
    const mn=Math.min(...pg,...pp),Un=num(m.U)||380,hv=Un>1000,min=hv?Un/1000:.5,norm=hv?Un/1000:1;
    const r={min:mn,low:min,norm,kabs:null,r20:null,level:0,text:''};
    if(mn<min){r.level=2;r.text='Изоляция '+fmtS(mn)+' МОм — ниже допустимых '+fmt(min,1)+' МОм: сушка, чистка или перемотка'}
    else if(mn<norm){r.level=1;r.text='Изоляция '+fmtS(mn)+' МОм — на пределе (желательно ≥ '+fmt(norm,1)+' МОм): просушить и повторить замер'}
    else r.text='Изоляция в норме (мин. '+fmtS(mn)+' МОм)';
    const a=num(m.r15),b=num(m.r60);
    if(a>0&&Number.isFinite(a)&&Number.isFinite(b)){r.kabs=b/a;if(r.kabs<1.3&&r.level<1&&mn<100){r.level=1;r.text+='; Kабс '+fmt(r.kabs,2)+' < 1,3 — изоляция увлажнена'}}
    if(Number.isFinite(t)&&Number.isFinite(mn)&&t!==20)r.r20=mn*Math.pow(2,(t-20)/10);
    if(!pg.length){res.partial='замер на корпус не сделан'}
    res.i=r;
  }
  const lv=[res.w,res.i].filter(Boolean).map(x=>x.level);
  if(lv.length)res.level=Math.max(...lv);
  if(!res.i)res.partial='изоляция не измерена';else if(!res.w&&!res.partial)res.partial='обмотки не измерены';
  if(res.level<0){res.partial='';res.title='—';res.badge='—'}
  else if(res.level===0&&res.partial){res.title='ЗАМЕР В НОРМЕ, ПРОВЕРКА НЕПОЛНАЯ';res.badge='Неполная'}
  else{res.title=LV[res.level];res.badge=['Годен','Внимание','Не годен'][res.level]}
  res.cls=res.level<0?'vn':res.level===0&&res.partial?'vp':'v'+res.level;
  return res;
}

/* ---------- инструменты ---------- */
function motorSelect({P,U,cos,eta,k,mat}){
  const I=P*1000/(Math.sqrt(3)*U*cos*eta),Ip=I*k,need=Ip*1.2;
  const D=BRK.find(b=>b>=I*1.1&&b*10>=need),C=BRK.find(b=>b>=I*1.1&&b*5>=need);
  const c=D?cable({I,In:D,U,phase:3,cos,mat:mat||'cu',lay:'air',len:0}):{err:1};
  return{I,Ip,D,C,cont:AC3.find(a=>a>=I),cable:c,Pin:P/eta};
}
/* сопротивление трансформатора току однофазного КЗ, Zт(1), Ом (0,4 кВ) */
const ZT={yy:{25:3.11,40:1.949,63:1.237,100:.779,160:.487,250:.312,400:.195,630:.129,1000:.081,1600:.054},
          dy:{25:.906,40:.562,63:.36,100:.226,160:.141,250:.09,400:.056,630:.042,1000:.027,1600:.017}};
function shortCircuit({kva,conn,L,S,mat,In,ch}){
  const z=ZT[conn][kva]/3,R=2*RHO[mat]*L/S,X=.00016*L,Ik=220/(z+Math.hypot(R,X)),up={B:5,C:10,D:20}[ch]*In,lo={B:3,C:5,D:10}[ch]*In;
  return{Ik,up,lo,Lmax:Math.max(0,(220/up-z)/Math.hypot(2*RHO[mat]/S,.00016)),level:Ik>=up?0:Ik>=lo?1:2};
}
function motorSpeed({P,n,f2}){
  const syn=[3000,1500,1000,750,600,500].reverse().find(s=>s>n);if(!syn||!(n>0))return null;
  const n2=f2>0?syn*f2/50-(syn-n):null;
  return{syn,poles:6000/syn,slip:(syn-n)/syn*100,M:9550*P/n,n2:n2>0?n2:null,u2:f2>0?Math.min(380,380*f2/50):null};
}
const PA=3.9083e-3,PB=-5.775e-7,PC=-4.183e-12;
function rtdR(type,t){const cu=type[0]==='M',r0=cu?+type.slice(1):+type.slice(2);
  return cu?r0*(1+.00428*t):r0*(1+PA*t+PB*t*t+(t<0?PC*(t-100)*t*t*t:0))}
function rtdT(type,R){let a=type[0]==='M'?-180:-200,b=type[0]==='M'?200:850;
  if(!(R>=rtdR(type,a)&&R<=rtdR(type,b)))return NaN;
  for(let i=0;i<60;i++){const c=(a+b)/2;rtdR(type,c)<R?a=c:b=c}return(a+b)/2}
/* термопары, мВ через 100 °C (ГОСТ Р 8.585) */
const TC={K:[0,4.096,8.138,12.209,16.397,20.644,24.905,29.129,33.275,37.326,41.276,45.119,48.838],
          J:[0,5.269,10.779,16.327,21.848,27.393,33.102,39.132],
          L:[0,6.862,14.560,22.843,31.492,40.299,49.108,57.859,66.466]};
function tcMv(type,t){const a=TC[type];if(!(t>=0&&t<=(a.length-1)*100))return NaN;
  const i=Math.min(a.length-2,Math.floor(t/100)),x=t/100-i,d=j=>j<0||j>=a.length-1?null:a[j+1]-a[j];
  const c=d(i+1)!=null?d(i+1)-d(i):d(i)-d(i-1);return a[i]+x*d(i)+x*(x-1)/2*c}
function tcT(type,mv){let a=0,b=(TC[type].length-1)*100;if(!(mv>=0&&mv<=tcMv(type,b)))return NaN;
  for(let i=0;i<50;i++){const c=(a+b)/2;tcMv(type,c)<mv?a=c:b=c}return(a+b)/2}
const scale=(x,a,b,c,d)=>c+(x-a)/(b-a)*(d-c);
function resistor(b){ // индексы цветов 0–9, 10 золото, 11 серебро
  const n=b.length,dg=b.slice(0,n-2),mul=b[n-2],tol=b[n-1];if(dg.some(x=>x>9))return null;
  const tl={0:null,1:1,2:2,5:.5,6:.25,7:.1,8:.05,10:5,11:10}[tol];
  return{R:dg.reduce((a,x)=>a*10+x,0)*(mul===10?.1:mul===11?.01:Math.pow(10,mul)),tol:tl==null?null:tl};
}
const api={num,fmt,fmtS,SECT,BRK,T,RHO,ampacity,kTemp,dropPct,cable,cableMark,power,zoneHours,avgPrice,LV,lineToPhase,evalMotor,motorSelect,ZT,shortCircuit,motorSpeed,rtdR,rtdT,TC,tcMv,tcT,scale,resistor};
if(typeof module!=='undefined')module.exports=api;else Object.assign(root,api);
})(typeof window!=='undefined'?window:globalThis);
