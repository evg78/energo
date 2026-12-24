// Справочник сообщений ткацких станков (данные из приложения «Электросхема RCi02 — ИИ-помощник»)
#include "ui.h"
#include "data.h"
#include <algorithm>
#include <cstdlib>
struct Rec{char k;str code,ru,en,uz,desc,lo;strs acts;int page,fl;};
static std::vector<Rec>R;struct Grp{str code;std::vector<int>r;bool info;long num;};static std::vector<Grp>G;static std::map<str,int>byCode;
static void ld(){if(!R.empty())return;str d=inflateBuf(d_errors,z_errors,r_errors);R.reserve(2800);for(auto&l:split(d,'\x1e')){strs f=split(l,'\x1f');if(f.size()<9)continue;Rec r;r.k=f[0][0];r.code=f[1];r.page=atoi(f[2].c_str());r.fl=atoi(f[3].c_str());r.ru=f[4];r.en=f[5];r.uz=f[6];r.desc=f[7];if(!f[8].empty())r.acts=split(f[8],'\x1d');r.lo=low(f[4]+" "+f[5]+" "+f[6]+"\x01"+f[7]+" "+f[8]);R.push_back(r);}
  for(size_t i=0;i<R.size();i++){auto it=byCode.find(R[i].code);int g;if(it==byCode.end()){g=G.size();byCode[R[i].code]=g;const str&c=R[i].code;G.push_back({c,{},false,isdigit((unsigned char)c[0])?atol(c.c_str()):1000000+atol(c.c_str()+4)*1000L+(has(c.substr(4),":")?atol(c.c_str()+c.rfind(':')+1):0)});}else g=it->second;G[g].r.push_back(i);if(!R[i].desc.empty()||!R[i].acts.empty())G[g].info=true;}
  std::stable_sort(G.begin(),G.end(),[](const Grp&a,const Grp&b){return a.num<b.num;});byCode.clear();for(size_t i=0;i<G.size();i++)byCode[G[i].code]=i;}
int errCount(){return 1677;}
static str gt(const Grp&g){for(char k:{'V','C','H'})for(int i:g.r)if(R[i].k==k&&!R[i].ru.empty())return R[i].ru;for(int i:g.r)if(!R[i].en.empty())return R[i].en;return "";}
static const char*src(char k){return k=='C'?"Каталог CRP / RCi / RCe":k=='V'?"Файл терминала станка":"Новый терминал RCi02 (MLC)";}
static void remember(const str&c){strs h=split(cfgS("erec"),',');str o=c;int n=1;for(auto&x:h)if(!x.empty()&&x!=c&&n<24){o+=","+x;n++;}cfgSet("erec",o);}
static void show(int gi){Grp&g=G[gi];remember(g.code);auto*t=new TextScr("Сообщение "+g.code);t->b.push_back({gt(g),TITLE});str en;for(int i:g.r)if(!R[i].en.empty()&&en.empty())en=R[i].en;if(!en.empty())t->b.push_back({en,SMALL});for(int i:g.r)if(!R[i].uz.empty()){t->b.push_back({R[i].uz,SMALL});break;}
  bool any=false;for(char k:{'C','H','V'})for(int i:g.r){Rec&r=R[i];if(r.k!=k||(r.desc.empty()&&r.acts.empty()))continue;any=true;t->b.push_back({"",RULE});str s=src(k);if(r.page)s+=fmt(", стр. %d руководства",r.page);if(r.fl&1)s+=", перевод с английского";if(r.fl&2)s+=", пояснение условное";t->b.push_back({s,SMALL});if(low(r.ru)!=low(gt(g)))t->b.push_back({r.ru,HEAD});if(!r.desc.empty()){t->b.push_back({"Что это значит",HEAD});t->b.push_back({r.desc,BODY});}
    if(!r.acts.empty()){t->b.push_back({"Что делать",HEAD});for(auto&a:r.acts)for(auto&l:split(a,'\n')){str x=trim(l);while(!x.empty()&&(x[0]=='-'||x[0]==' '))x=x.substr(1);if(!x.empty())t->b.push_back({x,ITEM});}}}
  if(!any){t->b.push_back({"",RULE});for(int i:g.r)t->b.push_back({str(src(R[i].k))+(R[i].page?fmt(", стр. %d",R[i].page):str("")),SMALL});t->b.push_back({"В документах есть только название этого сообщения, пояснения к нему нет.",BODY});}
  push(t);}
static int rowG(int y,int gi,int maxl){Grp&g=G[gi];int cx=MX+230;str c=g.code;int sz=46;while(tw(c,sz,true)>214&&sz>24)sz-=2;text(MX,y+14+(46-sz)/2,c,sz,true);strs l=wrap(gt(g),W-MX-cx-20,36,false,maxl);int yy=y+12;for(auto&x:l){text(cx,yy,x,36);yy+=44;}if(!g.info)text(cx,yy,"только название",26,false,MG),yy+=34;yy=std::max(yy,y+74);FillArea(MX,yy+8,W-2*MX,2,LG);hit(0,y,W,yy+8-y,[gi]{show(gi);});return yy+12;}
struct ErrList:Scr{str title;std::vector<int>g;std::vector<int>pg;int p=0;ErrList(const str&t,const std::vector<int>&v):title(t),g(v){}
  int ht(int gi){int n=wrap(gt(G[gi]),W-MX-(MX+230)-20,36,false,3).size();return std::max(12+n*44+(G[gi].info?0:34),74)+12;}
  void lay(){pg.assign(1,0);int y=HD+10;for(size_t i=0;i<g.size();i++){int h=ht(g[i]);if(y+h>H-FT-6){pg.push_back(i);y=HD+10;}y+=h;}}
  void draw()override{if(pg.empty())lay();header(title);if(g.empty()){para(MX,HD+80,W-2*MX,"Ничего не нашлось. Попробуйте другие слова или только начало слова.",44);}int y=HD+10;for(size_t i=pg[p];i<g.size()&&(p+1>=(int)pg.size()||(int)i<pg[p+1]);i++)y=rowG(y,g[i],3);pager(p,pg.size(),this,pg.size()>12?"−10 стр.":"",[this]{page(-10);},pg.size()>12?"+10 стр.":"",[this]{page(10);});}
  void page(int d)override{int n=std::max(0,std::min((int)pg.size()-1,p+d));if(n==p)return;p=n;redraw();}};
static void search(const str&q0){str q=low(trim(q0));if(q.empty())return;std::map<int,int>sc;strs w;for(auto&x:split(q,' '))if(!x.empty()){size_t n=ulen(x);str s=x;if(n>5)for(int i=0;i<2;i++){size_t k=s.size()-1;while(k&&((unsigned char)s[k]&0xC0)==0x80)k--;s=s.substr(0,k);}w.push_back(s);}
  bool num=!q.empty();for(char c:q)if(!isdigit((unsigned char)c)&&c!=':')num=false;
  for(size_t i=0;i<G.size();i++){int best=0;if(num){if(G[i].code==q)best=100;else if(G[i].code.compare(0,q.size(),q)==0)best=20;}else for(int r:G[i].r){int s=0;bool all=true;size_t sep=R[r].lo.find('\x01');for(auto&x:w){size_t p=R[r].lo.find(x);if(p==str::npos){all=false;break;}s+=p<sep?4:1;}if(all)best=std::max(best,s);}if(best)sc[i]=best;}
  std::vector<int>g;for(auto&x:sc)g.push_back(x.first);std::stable_sort(g.begin(),g.end(),[&](int a,int b){return sc[a]>sc[b];});push(new ErrList("Найдено: "+fmt("%d",(int)g.size()),g));}
static char kb[128];static void kbDone(char*t){if(t&&*t)search(t);else redraw();}
struct ErrPad:Scr{str q;std::vector<int>f;const int y1=HD+20,y2=HD+152,y3=796;
  void find(){f.clear();if(q.empty())return;str m="MLC:"+q;auto e=byCode.find(q);if(e!=byCode.end())f.push_back(e->second);for(size_t i=0;i<G.size()&&f.size()<40;i++)if(G[i].code!=q&&(G[i].code.compare(0,q.size(),q)==0||(has(q,":")&&G[i].code.compare(0,m.size(),m)==0)))f.push_back(i);}
  void press(const str&c){if(c=="<"){if(!q.empty())q.erase(q.size()-1);}else if(c=="C")q.clear();else if(q.size()<8)q+=c;find();redrawArea(y1,y3);}
  void draw()override{header("Ошибки станков");frame(MX,y1,W-2*MX,112,4);if(q.empty())text(MX+30,y1+32,"Введите номер с экрана станка",40,false,MG);else{text(MX+30,y1+14,q,76,true);FillArea(MX+34+tw(q,76,true),y1+20,4,72,BK);textR(W-MX-30,y1+38,f.empty()?str("нет такого"):fmt("вариантов: %d",(int)f.size()),32,false,DG);}
    int y=y2;if(q.empty()){strs h=split(cfgS("erec"),',');if(!h.empty()&&!h[0].empty()){text(MX,y,"Недавно смотрели",32,true,DG);y+=48;for(auto&c:h){auto i=byCode.find(c);if(i==byCode.end())continue;if(y+110>y3)break;y=rowG(y,i->second,2);}}else para(MX,y+20,W-2*MX,"В базе 1677 номеров сообщений: каталог CRP, RCi и RCe, файлы терминала и новый терминал RCi02. У 1256 есть пояснение, что делать. Интернет не нужен.",38,false,0,DG);}
    else for(int i:f){if(y+110>y3)break;y=rowG(y,i,2);}
    static const char*K[12]={"1","2","3","4","5","6","7","8","9",":","0","<"};int kw=(W-2*MX-32)/3,kh=112;for(int i=0;i<12;i++){int x=MX+(i%3)*(kw+16),yy=y3+8+(i/4*0+i/3)*(kh+14);str c=K[i];btn(x,yy,kw,kh,c=="<"?"Стереть":c,[this,c]{press(c);},i==11?0:2,i==11?38:60);}
    int by=H-FT+4,bw=(W-2*MX-32)/3;btn(MX,by,bw,FT-24,"Найти слова",[]{kb[0]=0;OpenKeyboard("Слова из сообщения",kb,120,KBD_NORMAL,kbDone);},1,36);btn(MX+bw+16,by,bw,FT-24,"Весь список",[]{std::vector<int>g;for(size_t i=0;i<G.size();i++)g.push_back(i);push(new ErrList("Все сообщения",g));},0,36);btn(MX+2*(bw+16),by,bw,FT-24,"Очистить",[this]{press("C");},0,36);}};
Scr*mkErrors(){ld();return new ErrPad;}
