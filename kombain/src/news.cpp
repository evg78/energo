// Агрегатор новостей: RSS и страницы сайтов, разделы, темы, источники
#include "ui.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <set>
enum{NAV=1,UZ=2,RU=4,WO=8,SC=16};
static const char*SN[5]={"Навои","Узбекистан","Россия","Мир","Наука"};
struct Src{const char*id,*name,*url;int sec,also,type;bool def;}; // type: 0 RSS, 1 список ссылок на странице, 2 Bing
static const Src S[]={
 {"bing1","Bing: Навоийская область","https://www.bing.com/news/search?q=%D0%9D%D0%B0%D0%B2%D0%BE%D0%B8%D0%B9%D1%81%D0%BA%D0%B0%D1%8F+%D0%BE%D0%B1%D0%BB%D0%B0%D1%81%D1%82%D1%8C&format=rss&setlang=ru&qft=sortbydate%3d%221%22",NAV,0,2,true},
 {"bing2","Bing: город Навои","https://www.bing.com/news/search?q=%D0%9D%D0%B0%D0%B2%D0%BE%D0%B8&format=rss&setlang=ru",NAV,0,2,true},
 {"nuznav","Nuz.uz: поиск «Навои»","https://nuz.uz/?s=%D0%9D%D0%B0%D0%B2%D0%BE%D0%B8",NAV,0,1,true},
 {"daryo","Daryo: раздел «Навои»","https://daryo.uz/ru/regions/navoi/",NAV,0,1,true},
 {"gazeta","Gazeta.uz","https://www.gazeta.uz/ru/rss/",UZ,NAV,0,true},
 {"kun","Kun.uz","https://kun.uz/news/rss?lang=ru",UZ,NAV,0,true},
 {"podr","Podrobno.uz","https://podrobno.uz/rss/",UZ,NAV,0,true},
 {"nuz","Nuz.uz","https://nuz.uz/feed",UZ,NAV,0,true},
 {"uza","УзА","https://uza.uz/ru/rss",UZ,NAV,0,true},
 {"tass","ТАСС","https://tass.ru/rss/v2.xml",RU,WO|SC,0,true},
 {"ifx","Интерфакс","https://www.interfax.ru/rss.asp",RU,WO,0,true},
 {"rbc","РБК","https://rssexport.rbc.ru/rbcnews/news/30/full.rss",RU,0,0,true},
 {"lenta","Лента.ру","https://lenta.ru/rss/news",RU,WO|SC,0,true},
 {"ria","РИА Новости","https://ria.ru/export/rss2/archive/index.xml",RU,0,0,false},
 {"euro","Euronews","https://ru.euronews.com/rss",WO,0,0,true},
 {"lentaw","Лента.ру: мир","https://lenta.ru/rss/news/world",WO,0,0,true},
 {"nplus","N+1","https://nplus1.ru/rss",SC,0,0,true}};
static const int NS=sizeof S/sizeof*S;
static const char*TN[8]={"Политика","Экономика","Общество","Происшествия","Спорт","Наука и техника","Культура","Остальное"};
struct It{str title,link,desc,full,src,cat;time_t t;int sec,top;bool rd,ft;};
static std::vector<It>N;static time_t nt=0;static bool ldd=false;static std::map<str,str>stat_;
static bool any(const str&l,std::initializer_list<const char*>w){for(auto x:w)if(has(l,x))return true;return false;}
static bool navoi(const str&t){str l=low(t);if(any(l,{"навоийск","навоиазот","навоийазот","навоиуран","навоийуран","в навои","город навои","города навои","городе навои","из навои","аэропорту навои","аэропорт навои","хокимият навои","нгмк","учкудук","карманин","хатырч","кызылтеп","навбахор","нуратин","канимех","тамдын","зарафшане","города зарафшан","мурунтау"}))return true;return has(l,"навои")&&!any(l,{"алишер","библиотек","театр","рукопис","поэт","наслед","памятник","музе","улиц","станци","метро","стих","произведен","чтени","университет","премии","имени"});}
static int topicOf(const str&c0,const str&title){str c=low(c0);auto f=[](const str&l)->int{if(any(l,{"спорт","футбол","хоккей","теннис","олимп","чемпион","матч"}))return 4;if(any(l,{"происшеств","кримин","силов","дтп","пожар","убий","суд ","арест","задержа","погиб","приговор"}))return 3;if(any(l,{"эконом","бизнес","финанс","недвиж","рынк","цен","банк","бюджет","экспорт","импорт","топлив","бензин","завод","производств","золот","инвест"}))return 1;if(any(l,{"наук","техн","космос","интернет","астроном","физик","биолог","ученые","смартфон"}))return 5;if(any(l,{"культур","музык","кино","театр","фильм","искусств"}))return 6;if(any(l,{"полит","президент","парламент","выбор","мид ","армия","операци","посол","министр"}))return 0;if(any(l,{"общест","здоров","образован","погод","туризм","путешеств","среда","из жизни","забота","полезное"}))return 2;return -1;};int r=c.empty()?-1:f(c);if(r<0)r=f(low(title));return r<0?7:r;}
static void save(){str o=fmt("%ld",(long)nt);for(auto&x:N){o+='\x1e';for(auto&f:{x.title,x.link,x.desc,x.full,x.src,x.cat}){o+=f;o+='\x1f';}o+=fmt("%ld\x1f%d\x1f%d\x1f%d\x1f%d",(long)x.t,x.sec,x.top,x.rd,x.ft);}writef(DIR_+"/news.dat",o);str q;for(auto&x:stat_)q+=x.first+"="+x.second+"\n";writef(DIR_+"/newsstat.txt",q);}
static void ld(){if(ldd)return;ldd=true;str d;if(readf(DIR_+"/news.dat",d)){strs r=split(d,'\x1e');nt=atol(r[0].c_str());for(size_t i=1;i<r.size();i++){strs f=split(r[i],'\x1f');if(f.size()<11)continue;N.push_back({f[0],f[1],f[2],f[3],f[4],f[5],(time_t)atol(f[6].c_str()),atoi(f[7].c_str()),atoi(f[8].c_str()),f[9]=="1",f[10]=="1"});}}if(readf(DIR_+"/newsstat.txt",d))for(auto&l:split(d,'\n')){size_t p=l.find('=');if(p!=str::npos)stat_[l.substr(0,p)]=l.substr(p+1);}}
static bool srcOn(int i){return cfgI(str("src_")+S[i].id,S[i].def);}
int newsMask(){return cfgI("sections",NAV|UZ|RU|WO);}
static bool shown(const It&x,int sec){return (x.sec&sec)&&(cfgI("topics",255)>>x.top&1);}
int newsUnread(){ld();int n=0,m=newsMask();for(auto&x:N)if(!x.rd&&shown(x,m))n++;return n;}
time_t newsTime(){ld();return nt;}
std::vector<Req>newsReqs(int m,int t0){std::vector<Req>r;for(int i=0;i<NS;i++)if(srcOn(i)&&((S[i].sec&m)||(S[i].also&m)))r.push_back({S[i].url,t0+i});return r;}
// ---- разбор
static str tag(const str&x,const char*n){str o=str("<")+n;size_t p=0;for(;;){p=x.find(o,p);if(p==str::npos)return "";char c=x[p+o.size()];if(c=='>'||c==' '||c=='\n'||c=='\r'||c=='\t')break;p++;}size_t a=x.find('>',p);if(a==str::npos||x[a-1]=='/')return "";size_t b=x.find(str("</")+n+">",a);if(b==str::npos)return "";str v=x.substr(a+1,b-a-1);size_t c=v.find("<![CDATA[");if(c!=str::npos){size_t e=v.rfind("]]>");if(e!=str::npos&&e>c)return v.substr(c+9,e-c-9);}return entities(v);}
static void tidy(str&s){static const char*CUT[]={"Самые быстрые новости в Телеграм","Сообщение "};size_t p=s.find(CUT[0]);if(p!=str::npos)s=s.substr(0,p);p=s.rfind(CUT[1]);if(p!=str::npos&&(has(s.substr(p),"появил")))s=s.substr(0,p);s=trim(s);}
static void add(It x,std::map<str,int>&seen){if(x.title.empty()||x.link.empty())return;auto i=seen.find(x.link);if(i!=seen.end()){It&o=N[i->second];o.sec|=x.sec;if(!x.full.empty())o.full=x.full;return;}str k="\x01"+low(x.title);if(seen.count(k)){N[seen[k]].sec|=x.sec;return;}x.top=topicOf(x.cat,x.title);seen[x.link]=N.size();seen[k]=N.size();N.push_back(x);}
static int parseRss(const str&b,const Src&s,std::map<str,int>&seen){int n=0;size_t p=0;while(n<60&&(p=b.find("<item",p))!=str::npos){size_t e=b.find("</item>",p);if(e==str::npos)break;str x=b.substr(p,e-p);p=e+7;It q={};q.title=htmlText(tag(x,"title"));for(auto&c:q.title)if(c=='\n')c=' ';q.link=trim(tag(x,"link"));if(q.link.empty())q.link=trim(tag(x,"guid"));q.desc=htmlText(tag(x,"description"));str f=tag(x,"yandex:full-text");if(f.empty())f=tag(x,"rbc_news:full-text");if(f.empty())f=tag(x,"content:encoded");q.full=htmlText(f);tidy(q.desc);tidy(q.full);if(q.full.size()<q.desc.size()+80)q.full.clear();if(q.desc==q.title)q.desc.clear();
    size_t cp=0;for(;;){size_t c=x.find("<category",cp);if(c==str::npos)break;str one=trim(tag(x.substr(c),"category"));if(!one.empty())q.cat+=(q.cat.empty()?"":", ")+one;cp=c+9;}
    q.t=rfcDate(tag(x,"pubDate"));if(!q.t)q.t=time(0);if(q.t>time(0)+7200)q.t=time(0);q.src=s.name;q.sec=s.sec;str lc=low(q.cat);
    if(s.type==2){q.src=trim(tag(x,"News:Source"));if(q.src.empty())q.src="Bing";if(has(low(q.src),"gismeteo")||has(low(q.title),"погода в "))continue;size_t u=q.link.find("url=");if(u!=str::npos){size_t z=q.link.find('&',u);q.link=urldec(q.link.substr(u+4,z==str::npos?z:z-u-4));}if(!navoi(q.title+" "+q.desc)||time(0)-q.t>200L*86400)continue;}
    else{str c1="|"+repl(lc,", ","|")+"|";if(s.sec==RU||s.sec==UZ){if(any(c1,{"|мир|","|в мире|","международн","за рубежом"}))q.sec=WO;}if(s.sec!=NAV&&any(c1,{"наук","космос"}))q.sec|=SC;if(s.sec==UZ&&navoi(q.title+" "+q.desc))q.sec|=NAV;}
    n++;add(q,seen);}return n;}
static int parseList(const str&b,const Src&s,std::map<str,int>&seen){int n=0;str host=str(s.url);host=host.substr(0,host.find('/',8));size_t p=0;std::set<str>u;while((p=b.find("<a",p))!=str::npos){size_t e=b.find("</a>",p);if(e==str::npos)break;str x=b.substr(p,e-p);p+=2;size_t h=x.find("href=");if(h==str::npos||h>x.find('>'))continue;char qu=x[h+5];size_t z=x.find(qu,h+6);if(z==str::npos)continue;str l=entities(x.substr(h+6,z-h-6));int y,m,d;size_t k=l.find("/20");if(k==str::npos||sscanf(l.c_str()+k,"/%4d/%2d/%2d/",&y,&m,&d)!=3)continue;if(l[0]=='/')l=host+l;if(l.compare(0,host.size(),host)!=0)continue;str t;size_t a=x.find("<h");if(a!=str::npos&&a+2<x.size()&&isdigit((unsigned char)x[a+2])){size_t c=x.find("</h",a);t=htmlText(x.substr(a,c==str::npos?c:c-a));}else t=htmlText(x.substr(x.find('>')+1));for(auto&c:t)if(c=='\n')c=' ';if(ulen(t)<25||ulen(t)>220||u.count(l))continue;u.insert(l);It q={};q.title=t;q.link=l;q.src=str(s.name).substr(0,str(s.name).find(':'));q.t=mk(y,m,d,0,0);q.sec=NAV;bool reg=!strcmp(s.id,"daryo");if(!reg&&!navoi(t))continue;if(time(0)-q.t>200L*86400)continue;n++;add(q,seen);}return n;}
void newsTake(std::vector<Resp>&g,int t0,int&ok,int&bad){ld();ok=bad=0;std::map<str,int>seen;for(size_t i=0;i<N.size();i++){seen[N[i].link]=i;seen["\x01"+low(N[i].title)]=i;}
  for(auto&r:g){int i=r.tag-t0;if(i<0||i>=NS)continue;str w=dmy(time(0));if(!r.err.empty()){bad++;stat_[S[i].id]="ошибка: "+r.err+", "+w;continue;}int n=S[i].type==1?parseList(r.body,S[i],seen):parseRss(r.body,S[i],seen);bool fine=n>0||(S[i].type!=0&&has(r.body,"<"));if(!fine){bad++;stat_[S[i].id]="ответ без новостей, "+w;}else{ok++;stat_[S[i].id]=fmt("новостей: %d, ",n)+w;}}
  time_t now=time(0);std::vector<It>k;std::stable_sort(N.begin(),N.end(),[](const It&a,const It&b){return a.t>b.t;});int cn=0;for(auto&x:N){long age=now-x.t;bool nav=x.sec&NAV;if(nav?age<200L*86400:(age<8L*86400&&cn<500)){if(!nav)cn++;k.push_back(std::move(x));}}N.swap(k);if(ok)nt=now;save();}
static void fetch(int m,const str&what){load(newsReqs(m,0),what,[](std::vector<Resp>&g){int ok,bad;newsTake(g,0,ok,bad);if(bad)toast(fmt("Загружено источников: %d, с ошибкой: %d. Подробности: Новости → Источники.",ok,bad));});}
// ---- статья
struct Art:TextScr{str link;int st=0;str err;Art():TextScr("Новость"){}
  int find(){for(size_t i=0;i<N.size();i++)if(N[i].link==link)return i;return -1;}
  void fill(){b.clear();laid=0;pg=0;int i=find();if(i<0)return;It&x=N[i];b.push_back({x.title,TITLE});b.push_back({x.src+", "+dmy(x.t)+(x.cat.empty()?"":" · "+x.cat),SMALL});if(!x.full.empty()){for(auto&l:split(x.full,'\n'))if(!l.empty())b.push_back({l,BODY});}else{if(!x.desc.empty())b.push_back({x.desc,BODY});if(st==2)b.push_back({"Полный текст загрузить не удалось: "+err+".",SMALL});}
    b.push_back({"",RULE});b.push_back({x.link,SMALL});act=x.full.empty()?"Полный текст":"";fact=[this]{get();};}
  void get(){int i=find();if(i<0)return;str L=link;load({{L,0}},"Загружаю статью",[this](std::vector<Resp>&g){int k=find();if(k<0||g.empty())return;if(!g[0].err.empty()){st=2;err=g[0].err;}else{str t=articleText(g[0].body);tidy(t);if(ulen(t)<120){st=2;err="сайт не отдал текст в понятном виде";}else{st=1;N[k].full=t;save();}}fill();});}};
static void openArt(const str&l){auto*a=new Art;a->link=l;for(auto&x:N)if(x.link==l&&!x.rd){x.rd=true;save();}a->fill();bool need=!a->act.empty();push(a);if(need&&online())a->get();}
// ---- список раздела
struct News:Scr{int si;int pg=0;std::vector<int>v;std::vector<int>ps;time_t stamp=0;size_t cnt=0;int top=0;News(int s):si(s){}
  void lay(){v.clear();ps.assign(1,0);for(size_t i=0;i<N.size();i++)if(shown(N[i],1<<si))v.push_back(i);int y=HD+104;for(size_t k=0;k<v.size();k++){int h=ht(N[v[k]]);if(y+h>H-FT-4){ps.push_back(k);y=HD+104;}y+=h;}stamp=nt;cnt=N.size();top=cfgI("topics",255);if(pg>=(int)ps.size())pg=ps.size()-1;}
  int ht(const It&x){return (int)wrap(x.title,W-2*MX-34,40,!x.rd,3).size()*49+62;}
  void draw()override{if(stamp!=nt||cnt!=N.size()||top!=cfgI("topics",255)||ps.empty())lay();header("Новости: "+str(SN[si]),"Обновить",[this]{fetch(1<<si,str("Загружаю: ")+SN[si]);});int x=MX,ww[5],sum=0;for(int i=0;i<5;i++){ww[i]=tw(SN[i],32,true)+36;sum+=ww[i];}int ex=(W-2*MX-sum)/5;for(int i=0;i<5;i++){int bw=ww[i]+ex;if(i==si)FillArea(x,HD+14,bw,68,BK);else frame(x,HD+14,bw,68,2);textC(x,bw,HD+29,SN[i],32,true,i==si?WH:BK);hit(x,HD,bw,96,[this,i]{si=i;pg=0;ps.clear();redraw();});x+=bw;}
    if(v.empty()){str m=nt?"Здесь пока пусто. Нажмите «Обновить». Если новости не появляются, проверьте выбор тем и источников.":"Новости ещё не загружены. Включите Wi-Fi и нажмите «Обновить».";para(MX,HD+180,W-2*MX,m,44);}
    int y=HD+104;for(size_t k=ps[pg];k<v.size()&&(pg+1>=(int)ps.size()||(int)k<ps[pg+1]);k++){const It&q=N[v[k]];int y0=y;if(!q.rd)FillArea(MX,y+20,14,14,BK);int yy=para(MX+34,y+4,W-2*MX-34,q.title,40,!q.rd,3,BK,49);text(MX+34,yy+2,fit(q.src+" · "+ago(q.t)+" · "+TN[q.top],W-2*MX-34,28),28,false,DG);y=y0+ht(q);FillArea(MX,y-8,W-2*MX,2,LG);str l=q.link;hit(0,y0,W,y-y0,[l]{openArt(l);});}
    pager(pg,ps.size(),this,"Прочитано всё",[this]{for(int i:v)N[i].rd=true;save();ps.clear();redraw();});}
  void page(int d)override{int p=pg+d;if(p<0||p>=(int)ps.size())return;pg=p;redraw();}};
// ---- источники и темы
struct Srcs:Scr{int pg=0;void draw()override{ld();header("Источники новостей");int y=HD+16,rh=(H-HD-FT-24)/9;for(int i=pg*9;i<NS&&i<pg*9+9;i++){bool on=srcOn(i);check(MX,y+(rh-56)/2,56,on);text(MX+84,y+16,S[i].name,40,true);str sc;for(int k=0;k<5;k++)if(((S[i].sec|S[i].also)>>k)&1)sc+=(sc.empty()?"":", ")+str(SN[k]);auto z=stat_.find(S[i].id);text(MX+84,y+68,fit((z==stat_.end()?str("ещё не загружался"):z->second)+" · "+sc,W-2*MX-90,27),27,false,DG);FillArea(MX,y+rh-4,W-2*MX,1,LG);hit(0,y,W,rh,[this,i]{cfgSet(str("src_")+S[i].id,srcOn(i)?0:1);redraw();});y+=rh;}pager(pg,(NS+8)/9,this);}void page(int d)override{int p=pg+d;if(p<0||p>(NS-1)/9)return;pg=p;redraw();}};
struct Topics:Scr{void draw()override{header("Темы новостей");int m=cfgI("topics",255),y=HD+24;y=para(MX,y,W-2*MX,"Показывать новости только на отмеченные темы. Тему программа определяет по рубрике сайта и словам в заголовке, поэтому иногда ошибается.",34,false,0,DG)+20;for(int i=0;i<8;i++){check(MX,y+20,60,m>>i&1);text(MX+90,y+26,TN[i],44,true);FillArea(MX,y+100,W-2*MX,1,LG);hit(0,y,W,102,[i]{cfgSet("topics",cfgI("topics",255)^(1<<i));redraw();});y+=104;}pager(0,1,this,"Отметить все",[]{cfgSet("topics",255);redraw();},"Снять все",[]{cfgSet("topics",0);redraw();});}};
Scr*mkSrcs(){return new Srcs;}Scr*mkTopics(){return new Topics;}
struct Hub:Scr{void draw()override{ld();header("Новости");int m=newsMask(),y=HD+24;text(MX,y,nt?"Загружены "+ago(nt):"Ещё не загружены",32,false,DG);y+=56;static const char*D[5]={"город и область","Gazeta.uz, Kun.uz, Podrobno.uz и другие","ТАСС, Интерфакс, РБК, Лента.ру","Euronews, Лента.ру и мировые рубрики","N+1, научные рубрики агентств"};for(int i=0;i<5;i++){int all=0,un=0;for(auto&x:N)if(shown(x,1<<i)){all++;un+=!x.rd;}bool on=m>>i&1;frame(MX,y,W-2*MX,142,3);check(MX+28,y+41,60,on);hit(MX,y,120,142,[i]{cfgSet("sections",newsMask()^(1<<i));redraw();});FillArea(MX+118,y,2,142,LG);text(MX+146,y+22,SN[i],50,true);text(MX+146,y+88,fit(D[i],W-2*MX-330,30),30,false,DG);textR(W-MX-28,y+28,un?fmt("%d",un):str("0"),50,true);textR(W-MX-28,y+88,fmt("из %d",all),28,false,DG);hit(MX+120,y,W-2*MX-120,142,[i]{push(new News(i));});y+=158;}
    text(MX,y+2,"Галочка: загружать раздел сейчас. Нажмите на раздел, чтобы читать.",28,false,DG);y+=60;int hw=(W-2*MX-20)/2;int tm=cfgI("topics",255),tn=0;for(int i=0;i<8;i++)tn+=tm>>i&1;btn(MX,y,hw,104,tn==8?str("Темы: все"):fmt("Темы: %d из 8",tn),[]{push(new Topics);},0,38);int sn=0;for(int i=0;i<NS;i++)sn+=srcOn(i);btn(MX+hw+20,y,hw,104,fmt("Источники: %d",sn),[]{push(new Srcs);},0,38);btn(MX,H-FT-16,W-2*MX,FT,"Загрузить отмеченные",[]{fetch(newsMask(),"Загружаю новости");},1,44);}};
Scr*mkNews(){return new Hub;}
void newsClear(){ld();N.clear();stat_.clear();nt=0;}
