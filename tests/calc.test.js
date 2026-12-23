const test=require('node:test'),a=require('node:assert'),C=require('../app/src/main/assets/calc.js');
const near=(x,y,e=.01)=>a.ok(Math.abs(x-y)<=e*Math.abs(y||1),x+' ≠ '+y);
test('числа',()=>{near(C.num('1 100,5'),1100.5);a.equal(C.num('обрыв'),Infinity);a.equal(C.num('>2000'),2000);a.ok(Number.isNaN(C.num('')));a.ok(Number.isNaN(C.num('1-2')))});
test('мощность',()=>{
  near(C.power({mode:'I',phase:3,U:380,I1:80,I2:'',I3:'',cos:.9}).P,47.39);
  near(C.power({mode:'I',phase:1,U:220,I1:10,cos:1}).P,2.2);
  const p=C.power({mode:'P',phase:3,U:380,pKw:37,pEff:90,pLoad:100,cos:.85});near(p.P,41.11);near(p.cur[0],73.5);
  near(C.power({mode:'M',phase:3,U:380,mA:100,mB:112,mK:40,mH:24,cos:.9}).P,20)});
test('зоны суток',()=>{a.deepEqual(C.zoneHours(8,24),{peak:8,semi:8,night:8});a.deepEqual(C.zoneHours(8,9),{peak:1,semi:8,night:0});a.deepEqual(C.zoneHours(20,12),{peak:4,semi:0,night:8});
  near(C.avgPrice({zone:1,tariff:1100,hours:24,start:'08:00',kPeak:1.5,kSemi:1/1.5,kNight:1}),1161.1,.001)});
test('поправки ПУЭ 1.3.3',()=>{near(C.kTemp('air',40),.79);near(C.kTemp('air',50),.61,.02);near(C.kTemp('ground',25),.89)});
test('кабель',()=>{
  const b={I:80,U:380,phase:3,cos:.9,mat:'cu',lay:'air',len:120,drop:5};
  let c=C.cable(b);a.equal(c.S,25);a.equal(c.In,80);a.ok(c.iDop>=80);
  c=C.cable({...b,temp:45});a.equal(c.S,50);             // жаркий цех: 35 → 120·0,92·0,707=78 < 80
  a.ok(C.cable({...b,temp:45,n:4}).S>=70);
  c=C.cable({...b,I:480});a.ok(c.m>1&&c.iDop>=500);
  a.equal(C.cable({I:16,U:220,phase:1,cos:1,mat:'cu',lay:'pipe',len:0}).S,1.5);
  near(C.ampacity(5,{mat:'cu',lay:'pipe',phase:3,n:2}),68);a.equal(C.ampacity(5,{mat:'cu',lay:'pipe',phase:1,n:2}),75);
  for(const m of['cu','al'])for(const l of['air','ground','pipe'])for(const p of[1,3]){const t=C.T[m][l][p].filter(x=>x!=null);a.deepEqual(t,[...t].sort((x,y)=>x-y))}});
const M=o=>C.evalMotor({U:380,conn:'Y',wMode:'phase',...o});
test('двигатель: обрыв и неполный замер',()=>{
  a.equal(M({w1:'∞',w2:1.5,w3:1.5,iU:500}).level,2);a.match(M({w1:'∞',w2:1.5,w3:1.5}).w.text,/фаза U/);
  a.match(M({wMode:'line',w1:'∞',w2:3,w3:'∞'}).w.text,/фаза U/);a.match(M({wMode:'line',w1:'∞',w2:'∞',w3:3}).w.text,/фаза V/);a.match(M({wMode:'line',w1:3,w2:'∞',w3:'∞'}).w.text,/фаза W/);
  a.equal(M({w1:1.5,w2:1.5}).level,-1);
  const p=M({w1:1.5,w2:1.5,w3:1.5});a.equal(p.level,0);a.notEqual(p.title,'ГОДЕН');a.equal(p.badge,'Неполная');
  a.equal(M({w1:1.5,w2:1.51,w3:1.5,iU:500}).title,'ГОДЕН')});
test('двигатель: изоляция',()=>{a.equal(M({iU:.4}).level,2);a.equal(M({iU:.8}).level,1);a.equal(M({iU:1}).i.level,0);a.equal(M({iU:0}).level,2);a.equal(M({iU:5,r15:4,r60:4.4}).i.level,1);near(M({iU:1,temp:40}).i.r20,4)});
test('линейные → фазные',()=>{C.lineToPhase(3,3.1,3.1-.0,'Y').forEach((x,i)=>near(x,[1.5,1.5,1.6][i]));
  const[u,v,w]=[4,5,6],s=u+v+w,ab=u*(v+w)/s,bc=v*(u+w)/s,ca=w*(u+v)/s;C.lineToPhase(ab,bc,ca,'D').forEach((x,i)=>near(x,[4,5,6][i]))});
test('выбор аппаратов',()=>{const r=C.motorSelect({P:37,U:380,cos:.85,eta:.9,k:7});near(r.I,73.5);a.equal(r.D,100);a.equal(r.C,125);a.equal(r.cont,80);a.ok(r.cable.iDop>=r.D)});
test('КЗ',()=>{const r=C.shortCircuit({kva:400,conn:'yy',L:50,S:2.5,mat:'cu',In:16,ch:'C'});near(r.Ik,226,.02);a.equal(r.level,0);const q=C.shortCircuit({kva:400,conn:'yy',L:r.Lmax,S:2.5,mat:'cu',In:16,ch:'C'});near(q.Ik,160,.03)});
test('обороты',()=>{const r=C.motorSpeed({P:37,n:1475,f2:25});a.equal(r.syn,1500);a.equal(r.poles,4);near(r.M,239.6);near(r.n2,725)});
test('датчики',()=>{near(C.rtdR('Pt100',100),138.51,1e-4);near(C.rtdT('Pt100',60.26),-100,1e-3);near(C.rtdR('Pt1000',200),1758.6,1e-4);near(C.rtdT('M50',71.4),100,1e-3);
  near(C.tcMv('K',250),10.153,.002);near(C.tcMv('K',50),2.023,.02);near(C.tcT('K',22.776),550,.002);near(C.tcMv('J',150),8.010,.002);a.equal(C.scale(12,4,20,0,10),5);a.deepEqual(C.resistor([4,7,2,10]),{R:4700,tol:5})});
