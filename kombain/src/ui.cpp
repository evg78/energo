#include <dlfcn.h>
#include "ui.h"
#include "data.h"
#include <cstring>
#include <ctime>
#include <cstdlib>
#include <algorithm>
#include <unistd.h>
#include <sys/stat.h>
using std::min;using std::max;
int W=1072,H=1448;const char*VER="1.2";str DIR_;
static std::vector<Hit>hits;static std::vector<std::unique_ptr<Scr>>st,trash;static std::map<int,ifont*>fonts;static int part=0;static bool fakeBold=false,boldKnown=false;static str note;
static std::map<str,str>cfg;
static void cfgSave(){str o;for(auto&x:cfg)o+=x.first+"="+x.second+"\n";writef(DIR_+"/settings.txt",o);}
int cfgI(const str&k,int d){auto i=cfg.find(k);return i==cfg.end()?d:atoi(i->second.c_str());}
str cfgS(const str&k,const str&d){auto i=cfg.find(k);return i==cfg.end()?d:i->second;}
void cfgSet(const str&k,const str&v){cfg[k]=v;cfgSave();}void cfgSet(const str&k,int v){cfgSet(k,fmt("%d",v));}
void hit(int x,int y,int w,int h,Fn f){hits.push_back({x,y,w,h,f});}
static ifont*fnt(int sz,bool b){int k=sz*2+b;auto i=fonts.find(k);if(i!=fonts.end())return i->second;ifont*f=OpenFont(b?"LiberationSans-Bold":"LiberationSans",sz,1);fonts[k]=f;return f;}
static int curF=-1,curC=-1;static void use(int sz,bool b,int col){int k=sz*2+b;if(k!=curF||col!=curC){SetFont(fnt(sz,b),col);curF=k;curC=col;}}
int tw(const str&s,int sz,bool b){use(sz,b,BK);return StringWidth(s.c_str());}
int text(int x,int y,const str&s,int sz,bool b,int col){if(!boldKnown){boldKnown=true;fakeBold=tw("Ширина жирного",40,true)==tw("Ширина жирного",40,false);}use(sz,b,col);DrawString(x,y,s.c_str());if(b&&fakeBold)DrawString(x+1,y,s.c_str());return StringWidth(s.c_str());}
void textR(int xr,int y,const str&s,int sz,bool b,int col){text(xr-tw(s,sz,b),y,s,sz,b,col);}
void textC(int x,int w,int y,const str&s,int sz,bool b,int col){text(x+(w-tw(s,sz,b))/2,y,s,sz,b,col);}
static size_t cut1(const str&s,size_t n){while(n>0&&n<s.size()&&((unsigned char)s[n]&0xC0)==0x80)n--;return n;}
str fit(const str&s,int w,int sz,bool b){if(tw(s,sz,b)<=w)return s;size_t lo=0,hi=s.size();while(lo<hi){size_t m=(lo+hi+1)/2;if(tw(s.substr(0,cut1(s,m))+"…",sz,b)<=w)lo=m;else hi=m-1;}return trim(s.substr(0,cut1(s,lo)))+"…";}
strs wrap(const str&s,int w,int sz,bool b,int maxl){strs out;int sp=tw(" ",sz,b);for(auto&p:split(s,'\n')){str line;int lw=0;for(auto&wd0:split(p,' ')){if(wd0.empty())continue;str wd=wd0;int ww=tw(wd,sz,b);
      while(ww>w){size_t lo=1,hi=wd.size();while(lo<hi){size_t m=(lo+hi+1)/2;if(tw(wd.substr(0,cut1(wd,m)),sz,b)<=w)lo=m;else hi=m-1;}lo=cut1(wd,lo);if(!lo)break;if(!line.empty()){out.push_back(line);line.clear();lw=0;}out.push_back(wd.substr(0,lo));wd=wd.substr(lo);ww=tw(wd,sz,b);}
      if(line.empty()){line=wd;lw=ww;}else if(lw+sp+ww<=w){line+=" "+wd;lw+=sp+ww;}else{out.push_back(line);line=wd;lw=ww;}}
    if(!line.empty())out.push_back(line);if(maxl&&(int)out.size()>maxl)break;}
  if(maxl&&(int)out.size()>maxl){out.resize(maxl);str&l=out.back();l=tw(l+"…",sz,b)<=w?l+"…":fit(l+"………",w,sz,b);}
  return out;}
int para(int x,int y,int w,const str&s,int sz,bool b,int maxl,int col,int lh){if(!lh)lh=lhOf(sz);for(auto&l:wrap(s,w,sz,b,maxl)){text(x,y,l,sz,b,col);y+=lh;}return y;}
void frame(int x,int y,int w,int h,int t,int c){FillArea(x,y,w,t,c);FillArea(x,y+h-t,w,t,c);FillArea(x,y,t,h,c);FillArea(x+w-t,y,t,h,c);}
void btn(int x,int y,int w,int h,const str&s,Fn f,int style,int sz){if(style==1)FillArea(x,y,w,h,BK);else if(style==2)FillArea(x,y,w,h,VL);if(style!=1)frame(x,y,w,h,style==3?2:3,style==3?LG:BK);while(sz>26&&tw(s,sz,true)>w-24)sz-=2;textC(x,w,y+(h-sz*115/100)/2,fit(s,w-12,sz,true),sz,true,style==1?WH:BK);if(f)hit(x,y,w,h,f);}
void check(int x,int y,int s,bool on){frame(x,y,s,s,4);if(on){for(int i=0;i<9;i++){DrawLine(x+s*22/100,y+s*48/100+i-4,x+s*42/100,y+s*70/100+i-4,BK);DrawLine(x+s*42/100,y+s*70/100+i-4,x+s*80/100,y+s*26/100+i-4,BK);}}}
static std::map<int,std::pair<int,const unsigned char*>>ico;static str icoB;
void icon(int id,int x,int y,int s){if(ico.empty()){icoB=inflateBuf(d_icons,z_icons,r_icons);size_t p=0;while(p+6<=icoB.size()){const unsigned char*q=(const unsigned char*)icoB.data()+p;int S=q[2]|q[3]<<8;ico[q[0]]={S,q+6};p+=6+(size_t)S*S/2;}}
  auto i=ico.find(id);if(i==ico.end())return;int S=i->second.first;const unsigned char*d=i->second.second;
  for(int r=0;r<s;r++){int y0=r*S/s,y1=max(y0+1,(r+1)*S/s),x0r=-1,pv=-1;for(int c=0;c<=s;c++){int v=-1;if(c<s){int a=c*S/s,b=max(a+1,(c+1)*S/s),sum=0,n=0;for(int yy=y0;yy<y1;yy++)for(int xx=a;xx<b;xx++){int o=yy*S+xx;sum+=(o&1)?d[o/2]&15:d[o/2]>>4;n++;}v=(sum+n/2)/n;}if(v!=pv){if(pv>=0&&pv<15)FillArea(x+x0r,y+r,c-x0r,1,pv*0x111111);x0r=c;pv=v;}}}}
static str clock_(){DT d=dt(time(0));return fmt("%d:%02d",d.h,d.mi);}
static str progress(int kind);
void header(const str&t,const str&right,Fn rf,int kind){int bx=0;if(st.size()>1){for(int i=0;i<9;i++){DrawLine(62,30+i-4,38,52+i-4,BK);DrawLine(38,52+i-4,62,74+i-4,BK);}bx=60;hit(0,0,240,HD,pop);}
  int xr=W-MX;str pr=progress(0);if(!right.empty()){bool b=kind&&busy(kind);str l=b?"Стоп "+progress(kind):right;int w=max(tw(right,34,true),tw(l,34,true))+48;btn(W-MX-w,20,w,68,l,b?Fn([kind]{stopJob(kind);redraw();}):rf,b?1:0,34);xr-=w+20;}else{str c=pr.empty()?clock_():"загрузка "+pr;textR(xr,34,c,34,!pr.empty(),pr.empty()?DG:BK);xr-=tw(c,34,!pr.empty())+24;}
  text(MX+bx,26,fit(t,xr-MX-bx,46,true),46,true);FillArea(0,HD-4,W,4,BK);}
void pager(int pg,int n,Scr*s,const str&a,Fn fa,const str&b,Fn fb){int y=H-FT;FillArea(0,y,W,3,BK);int bw=150;
  auto ar=[&](int x,int dir,bool en){int c=en?BK:LG,cx=x+bw/2;for(int i=0;i<9;i++){DrawLine(cx-dir*12,y+34+i,cx+dir*12,y+56+i,c);DrawLine(cx+dir*12,y+56+i,cx-dir*12,y+78+i,c);}if(en)hit(x,y,bw,FT,[=]{s->page(dir);});};
  if(n>1){ar(0,-1,pg>0);ar(W-bw,1,pg<n-1);}str p=n>1?fmt("%d из %d",pg+1,n):"";
  int x0=n>1?bw:MX,x1=n>1?W-bw:W-MX;if(a.empty()){if(n>1)textC(x0,x1-x0,y+38,p,36,false,DG);return;}
  int pw=n>1?tw(p,32)+36:0;if(b.empty()){btn(x0+pw,y+18,x1-x0-pw,FT-32,a,fa,0,36);}else{int w=(x1-x0-pw-16)/2;btn(x0+pw,y+18,w,FT-32,a,fa,0,36);btn(x0+pw+w+16,y+18,w,FT-32,b,fb,0,36);}if(n>1)text(x0+8,y+40,p,32,false,DG);}
// ---- загрузки. Всё идёт в фоне, экран не блокируется
struct Job{int id,kind,total,done;str label;std::vector<Resp>got;std::function<void(std::vector<Resp>&)>fin;}; // kind 0 — короткая загрузка открытого экрана
static std::vector<Job>jobs;static int jobId=0,toastY=0,pend=0;static long lastDraw=0,lastPing=0;static bool down=false;
static long ms_(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000L+t.tv_nsec/1000000;}
static Job*fg(){for(auto&j:jobs)if(!j.kind)return &j;return 0;}
bool busy(int k){for(auto&j:jobs)if(j.kind==k)return true;return false;}
static str progress(int k){int d=0,t=0;for(auto&j:jobs)if(j.kind&&(!k||j.kind==k)){d+=j.done;t+=j.total;}return t?fmt("%d из %d",d,t):str();}
static void dropFg(){for(size_t i=0;i<jobs.size();)if(!jobs[i].kind){net::cancel(jobs[i].id);jobs.erase(jobs.begin()+i);}else i++;}
static void box(){Job*j=fg();if(!j&&note.empty())return;int y=H-FT-170,h=140;int sz=38;
  if(j){FillArea(20,y,W-40,h,BK);text(56,y+26,fit(j->label,W-40-300,38,true),38,true,WH);text(56,y+80,"Можно не ждать и уйти с экрана",32,false,WH);int bw=230;FillArea(W-40-bw,y+28,bw,84,WH);textC(W-40-bw,bw,y+48,"Отмена",36,true);hit(20,y,W-40,h,[]{});hit(W-40-bw,y,bw,h,[]{dropFg();redraw();});}
  else{strs l=wrap(note,W-140,sz,true,4);h=l.size()*lhOf(sz)+48;y=H-FT-h-24;toastY=y;FillArea(20,y,W-40,h,BK);int yy=y+24;for(auto&x:l){text(60,yy,x,sz,true,WH);yy+=lhOf(sz);}}}
static void paint(){curF=-1;hits.clear();ClearScreen();if(!st.empty())st.back()->draw();box();}
// во время обработки события экран не трогаем: в конце выводим всё одним обновлением
static int quiet=0;static bool dAll=false,dFull=false;static int dy0=1<<30,dy1=0;
void redraw(bool full){if(quiet){dAll=true;dFull|=full;return;}paint();if(full||++part>=7){part=0;FullUpdate();}else PartialUpdate(0,0,W,H);}
void redrawArea(int y0,int y1){if(quiet){dy0=min(dy0,y0);dy1=max(dy1,y1);return;}paint();PartialUpdate(0,y0,W,y1-y0);}
struct Batch{Batch(){quiet++;}~Batch(){if(--quiet)return;bool a=dAll,f=dFull;int y0=dy0,y1=dy1;dAll=dFull=false;dy0=1<<30;dy1=0;if(a)redraw(f);else if(y1>y0)redrawArea(y0,y1);}};
void toast(const str&s){note=s;redraw();}
static str finMsg;static bool wxQuiet=false,userStop=false; // автоматическое обновление погоды не показывает сообщение об ошибке
static void tick();
static void arm(){SetHardTimer("kbnet",tick,250);}
// приходит по одному-два ответа за раз, чтобы нажатия обрабатывались без задержки
static void tick(){if(jobs.empty())return;struct Wg{Wg(){stage("обработка загруженного");watch(60);}~Wg(){stage("работа");watch(0);}}wg;Batch bb;
  long now=ms_();if(now-lastPing>8000||!lastPing){lastPing=now;static int(*ping)()=(int(*)())dlsym(RTLD_DEFAULT,"NetMgrPing");if(ping)ping();}
  std::vector<Resp>r;net::take(r,2);bool moved=false;for(auto&x:r){for(size_t i=0;i<jobs.size();i++)if(jobs[i].id==x.job){Job&j=jobs[i];j.done++;moved=true;if(j.kind==J_WX){if(wxTake(x))pend|=CH_WX;}else if(j.kind==J_NEWS){newsTake(x);pend|=CH_NEWS;}else j.got.push_back(std::move(x));break;}}
  for(size_t i=0;i<jobs.size();)if(jobs[i].done>=jobs[i].total){Job j=std::move(jobs[i]);jobs.erase(jobs.begin()+i);i=0;if(j.kind==J_WX){str m=wxFin();if(!m.empty()&&!wxQuiet)finMsg+=(finMsg.empty()?"":" ")+m;pend|=CH_WX;}else if(j.kind==J_NEWS){str m=newsFin();if(!m.empty())finMsg+=(finMsg.empty()?"":" ")+m;pend|=CH_NEWS|CH_NEWSEND;}else{if(j.fin)j.fin(j.got);redraw();}}else i++;
  int w=st.empty()?0:st.back()->wants();bool idle=jobs.empty();if(idle){iv_sleepmode(1);if(!finMsg.empty()&&st.size()<=2){note=finMsg;redraw();}finMsg.clear();}
  if(!down&&(pend&w)){bool nowOk=(pend&w&(CH_WX|CH_NEWSEND))||now-lastDraw>3500||idle;if(nowOk){pend=0;lastDraw=now;redraw();}}else if(moved||idle)redrawArea(0,HD);
  if(!jobs.empty())arm();}
bool online(){return QueryNetwork()&NET_CONNECTED;}
bool ensureNet(){if(online())return true;watch(0);stage("подключение Wi-Fi");int e=NetConnect2(NULL,1);stage("работа");watch(40);if(e!=NET_OK&&!online()){toast("Нет подключения к Wi-Fi. Показываю то, что сохранено.");return false;}return true;}
static void start(Job&&j,const std::vector<Req>&r){iv_sleepmode(0);lastPing=0;int id=j.id;jobs.push_back(std::move(j));net::submit(id,r);redraw();arm();}
void load(const std::vector<Req>&r0,const str&l,std::function<void(std::vector<Resp>&)>done){note.clear();if(!ensureNet())return;dropFg();std::vector<Req>r=r0;for(auto&x:r)x.prio=0;start({++jobId,0,(int)r.size(),0,l,{},done},r);}
bool background(int kind,const std::vector<Req>&r){if(busy(kind))return true;if(r.empty()){toast("Не выбран ни один источник");return false;}note.clear();if(!ensureNet())return false;if(kind==J_NEWS)newsBegin();start({++jobId,kind,(int)r.size(),0,"",{},nullptr},r);return true;}
void stopJob(int k){userStop=true;for(size_t i=0;i<jobs.size();)if(jobs[i].kind==k){net::cancel(jobs[i].id);jobs.erase(jobs.begin()+i);if(k==J_WX)wxFin();else newsFin();pend|=CH_NEWSEND;}else i++;if(jobs.empty())iv_sleepmode(1);}
void wxRefresh(bool quiet){if(quiet&&(!online()||busy(J_WX)||time(0)-wxTime()<1800))return;wxQuiet=quiet;background(J_WX,wxReqs());}
void newsRefresh(int m){background(J_NEWS,newsReqs(m));}
// ---- навигация
void push(Scr*s){note.clear();dropFg();st.emplace_back(s);redraw(st.size()==2);}
void pop(){note.clear();dropFg();if(st.size()<=1){CloseApp();return;}trash.push_back(std::move(st.back()));st.pop_back();redraw(st.size()==1);}
void home(){note.clear();dropFg();while(st.size()>1){trash.push_back(std::move(st.back()));st.pop_back();}redraw(true);}
// ---- длинный текст
void TextScr::lay(){int fs=cfgI("font",42);if(laid==fs)return;laid=fs;pages.clear();pages.emplace_back();int top=HD+28,bot=H-FT-14,y=top,w=W-2*MX;
  for(size_t bi=0;bi<b.size();bi++){auto&k=b[bi];int sz=fs,col=BK,x=MX,lh,gap=fs*45/100;bool bd=false;if(k.k==RULE){if(y+30>bot){pages.emplace_back();y=top;}else if(y>top){pages.back().push_back({"",0,false,LG,MX,y+8,1});y+=30;}continue;}
    if(k.k==HEAD){bd=true;if(y>top)y+=fs/3;gap=fs/4;}if(k.k==TITLE){bd=true;sz=fs*118/100;gap=fs/3;}if(k.k==SMALL){sz=max(28,fs*74/100);col=DG;gap=fs/3;}if(k.k==ITEM)x+=fs*85/100;lh=lhOf(sz);
    strs l=wrap(k.s,W-MX-x,sz,bd);if((k.k==HEAD)&&y+lh*3>bot&&y>top){pages.emplace_back();y=top;}
    for(size_t i=0;i<l.size();i++){if(y+lh>bot){pages.emplace_back();y=top;}if(k.k==ITEM&&i==0)pages.back().push_back({"•",sz,true,BK,MX+6,y,0});pages.back().push_back({l[i],sz,bd,col,x,y,0});y+=lh;}y+=gap;}
  while(pages.size()>1&&pages.back().empty())pages.pop_back();if(pg>=(int)pages.size())pg=pages.size()-1;}
void TextScr::draw(){lay();header(title);for(auto&l:pages[pg]){if(l.rule)FillArea(MX,l.y,W-2*MX,3,l.col);else text(l.x,l.y,l.s,l.sz,l.b,l.col);}
  auto fz=[this](int d){int f=cfgI("font",42)+d;if(f<34||f>66)return;cfgSet("font",f);redraw();};
  if(!act.empty())pager(pg,pages.size(),this,act,fact,"A− / A+",[=]{int f=cfgI("font",42)+6;cfgSet("font",f>60?36:f);redraw();});else pager(pg,pages.size(),this,"A−",[=]{fz(-4);},"A+",[=]{fz(4);});}
void TextScr::page(int d){int p=pg+d;if(p<0||p>=(int)pages.size())return;pg=p;redraw();}
// ---- главный экран
struct Home:Scr{void draw()override{DT d=dt(time(0));text(MX,30,"Комбайн",46,true);str pr=progress(0);textR(W-MX,38,pr.empty()?fmt("%d:%02d   заряд %d %%",d.h,d.mi,GetBatteryPower()):"загрузка "+pr,34,!pr.empty(),pr.empty()?DG:BK);FillArea(0,HD-4,W,4,BK);
    str day=WD[d.wd];day=fmt("%s, %d %s",day.c_str(),d.d,MON[d.m]);static const char*UP[7]={"Воскресенье","Понедельник","Вторник","Среда","Четверг","Пятница","Суббота"};day=str(UP[d.wd])+fmt(", %d %s",d.d,MON[d.m]);
    text(MX,HD+22,day,38);textR(W-MX,HD+22,"Навои",38,true);
    int y=HD+84,h=330;frame(MX,y,W-2*MX,h,3);hit(MX,y,W-2*MX,h,[]{push(mkWeather());});WxShort w=wxShort();
    if(w.ok){icon(w.icon,MX+24,y+34,250);int tx=MX+300;int t=text(tx,y+22,w.temp,130,true);text(tx+t+30,y+52,"ощущается",32,false,DG);text(tx+t+30,y+92,w.feels,46,true);int yy=para(tx,y+176,W-2*MX-320,w.desc,40,true,1);yy=para(tx,yy+2,W-2*MX-320,w.line,34,false,1);para(tx,yy+4,W-2*MX-320,w.upd,28,false,1,w.old?BK:MG);}
    else{icon(2,MX+24,y+40,240);text(MX+300,y+60,"Погода",56,true);para(MX+300,y+140,W-2*MX-330,busy(J_WX)?"Загружается. Остальными разделами можно пользоваться.":"Ещё не загружена. Нажмите «Обновить всё» внизу или этот блок.",36,false,3);}
    int ty=y+h+24,tw2=(W-2*MX-24)/2,th=206;int un=newsUnread();time_t nt=newsTime();
    struct T{int ic;str a,b;Fn f;}t[4]={{I_ERR,"Ошибки станков",fmt("%d номеров, без интернета",errCount()),[]{push(mkErrors());}},{I_NEWS,"Новости",un?fmt("%d непрочитанных",un):nt?str("всё прочитано"):str((busy(J_NEWS)?"загружаются":"ещё не загружены")),[]{push(mkNews());}},{I_FACT,"Факты","интересное и необычное",[]{push(mkFacts());}},{I_GEAR,"Настройки","шрифт, источники, версия",[]{push(mkSettings());}}};
    for(int i=0;i<4;i++){int x=MX+(i%2)*(tw2+24),yy=ty+(i/2)*(th+24);frame(x,yy,tw2,th,3);icon(t[i].ic,x+18,yy+20,100);para(x+132,yy+26,tw2-144,t[i].a,42,true,2,BK,46);text(x+22,yy+th-54,fit(t[i].b,tw2-40,30),30,false,DG);hit(x,yy,tw2,th,t[i].f);}
    int fy=ty+2*(th+24)+4,fh=H-FT-fy-12;str f=dayFact();FillArea(MX,fy,W-2*MX,3,LG);text(MX,fy+14,"Факт дня",32,true,DG);int fz=46;while(fz>34&&(int)wrap(f,W-2*MX,fz).size()*lhOf(fz)>fh-58)fz-=2;para(MX,fy+56,W-2*MX,f,fz,false,max(1,(fh-58)/lhOf(fz)));hit(MX,fy,W-2*MX,fh,[]{push(mkFacts());});
    int by=H-FT;if(busy(J_WX)||busy(J_NEWS))btn(MX,by+4,W-2*MX-250,FT-24,"Остановить загрузку",[]{stopJob(J_WX);stopJob(J_NEWS);redraw();},0,40);else btn(MX,by+4,W-2*MX-250,FT-24,"Обновить всё",[]{all();},1,40);btn(W-MX-230,by+4,230,FT-24,"Выход",[]{CloseApp();},0,40);}
  static void all(){wxQuiet=false;if(!background(J_WX,wxReqs()))return;newsRefresh(newsMask());}
  int wants()override{return CH_WX|CH_NEWS|CH_NEWSEND;}
};
static void minute(){if(st.size()==1&&jobs.empty())redrawArea(0,HD);SetWeakTimer("kbmin",minute,60000);}
// ---- события
static int px,py;
static void tap(int x,int y){if(!note.empty()){note.clear();redraw();if(y>=toastY&&y<H-FT)return;}for(int i=hits.size()-1;i>=0;i--){Hit&h=hits[i];if(x>=h.x&&x<h.x+h.w&&y>=h.y&&y<h.y+h.h){Fn f=h.f;f();return;}}}
static void initApp(){stage("чтение настроек");W=ScreenWidth();H=ScreenHeight();str s;if(readf(DIR_+"/settings.txt",s))for(auto&l:split(s,'\n')){size_t p=l.find('=');if(p!=str::npos)cfg[l.substr(0,p)]=l.substr(p+1);}
  net::init(DIR_);stage("загрузка фактов");factsInit();st.emplace_back(new Home);SetWeakTimer("kbmin",minute,60000);}
static int handler2(int t,int a,int b){trash.clear();std::unique_ptr<Batch>bb;if(t==EVT_POINTERUP||t==EVT_KEYPRESS||t==EVT_KEYRELEASE)bb.reset(new Batch);switch(t){
  case EVT_INIT:initApp();return 0;
  case EVT_SHOW:{stage("первый экран");redraw(true);str p=guardStarted();stage("работа");if(!p.empty())toast("Прошлый раз: "+p+". Сфотографируйте это сообщение.");else if(time(0)-wxTime()>3600)SetHardTimer("kbauto",[]{if(userStop)return;watch(40);wxRefresh(true);watch(0);},1500);return 0;}
  case EVT_POINTERDOWN:px=a;py=b;down=true;return 1;
  case EVT_POINTERUP:if(down){down=false;int dx=a-px,dy=b-py;if(abs(dx)>140&&abs(dx)>abs(dy)*3/2){if(!st.empty())st.back()->page(dx<0?1:-1);}else if(abs(dx)<60&&abs(dy)<60)tap(px,py);}return 1;
  case EVT_KEYPRESS:switch(a){case IV_KEY_NEXT:case IV_KEY_NEXT2:case IV_KEY_RIGHT:st.back()->page(1);return 1;case IV_KEY_PREV:case IV_KEY_PREV2:case IV_KEY_LEFT:st.back()->page(-1);return 1;case IV_KEY_BACK:pop();return 1;case IV_KEY_HOME:case IV_KEY_MENU:return 1;}return 0;
  case EVT_KEYRELEASE:if(a==IV_KEY_MENU){if(st.size()>1)home();return 1;}if(a==IV_KEY_HOME){if(st.size()>1)home();else CloseApp();return 1;}return 0;
  case EVT_EXIT:for(auto&j:jobs)net::cancel(j.id);if(busy(J_NEWS))newsFin();jobs.clear();ClearTimer(tick);if(!net::shutdown())_exit(0);ClearTimer(minute);for(auto&f:fonts)CloseFont(f.second);fonts.clear();return 0;}
  return 0;}
static int handler(int t,int a,int b){static int deep=0;if(!deep++)watch(isStarted()?40:15);int r=handler2(t,a,b);if(!--deep)watch(isStarted()?0:25);return r;}
int main(){W=1072;H=1448;const char*e=getenv("KB_DIR");DIR_=e?e:"/mnt/ext1/system/config/kombain";mkdir(DIR_.c_str(),0755);guardInit(DIR_,e?DIR_:str("/mnt/ext1"));stage("включение InkView");watch(25);InkViewMain(handler);return 0;}
