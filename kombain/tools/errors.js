// Собирает единую базу сообщений из данных проекта evg78/rci02 (www/js/data)
const fs=require('fs');global.window=global;const D=process.argv[2]+'/www/js/data/';
for(const f of ['vdw_msgs','crp_catalog','hmi_data'])eval(fs.readFileSync(D+f+'.js','utf8'));
const out=[];const cl=s=>String(s||'').replace(/[\x1d-\x1f]/g,' ').replace(/\r/g,'').replace(/[ \t]+/g,' ').replace(/\n +/g,'\n').trim();
const push=(k,code,page,fl,ru,en,uz,desc,acts)=>out.push([k,cl(code),page||0,fl||0,cl(ru),cl(en),cl(uz),cl(desc),acts.map(cl).filter(Boolean).join('\x1d')].join('\x1f'));
let c=Sim.CRPCAT,s=c.s;c.r.forEach(r=>push('C',r[0],r[2],0,r[1],'','',r[3]>=0?s[r[3]]:'',(r[4]||[]).map(i=>s[i])));
let v=Sim.VDWMSG,t=v.s;v.r.forEach(r=>push('V',r[0],0,(r[3]&6)?1:0,t[r[1]]||'',t[r[2]]||'','',r[4]>=0?t[r[4]]:'',r[5]>=0?[t[r[5]]]:[]));
RC.HMIDATA.msgs.forEach(m=>push('H',m.c,0,m.cond?2:0,m.ru||m.en||m.uz,m.en&&m.ru?m.en:'',m.uz||'',m.d||'',m.a||[]));
fs.writeFileSync(process.argv[3],out.join('\x1e'));
const k={};out.forEach(x=>k[x[0]]=(k[x[0]]||0)+1);console.log(out.length,k,'с пояснением',out.filter(x=>x.split('\x1f')[7]||x.split('\x1f')[8]).length);
const byc={};out.forEach(x=>{const f=x.split('\x1f');(byc[f[1]]=byc[f[1]]||[]).push(f)});console.log('номеров',Object.keys(byc).length,'номеров с пояснением',Object.values(byc).filter(a=>a.some(f=>f[7]||f[8])).length);
[ '1','214','3716','415','2074'].forEach(n=>console.log(n,(byc[n]||[]).map(f=>f.join(' | ').slice(0,420))));
console.log(out.filter(x=>x[0]=='H').slice(0,3).map(x=>x.replace(/[\x1d-\x1f]/g,' | ').slice(0,400)));
console.log('длинные заголовки',Math.max(...out.map(x=>x.split('\x1f')[4].length)),'нечисловые коды',out.filter(x=>!/^\d+$/.test(x.split('\x1f')[1])).map(x=>x.split('\x1f')[1]).slice(0,30));
