#pragma once
#include "util.h"
#include <memory>
#include <inkview.h>
typedef std::function<void()> Fn;
struct Hit{int x,y,w,h;Fn f;};
enum{CH_WX=1,CH_NEWS=2,CH_NEWSEND=4}; // что изменилось в фоне
struct Scr{virtual~Scr(){} virtual void draw()=0; virtual void page(int){} virtual int wants(){return 0;} };
extern int W,H; extern const char*VER;
const int DG=0x444444,MG=0x777777,LG=0xBBBBBB,VL=0xE6E6E6,BK=0x000000,WH=0xffffff;
const int HD=108,FT=112,MX=44; // шапка, низ, поля
void hit(int x,int y,int w,int h,Fn f);
void push(Scr*s); void pop(); void home(); void redraw(bool full=false); void redrawArea(int y0,int y1);
int tw(const str&s,int sz,bool b=false);
int text(int x,int y,const str&s,int sz,bool b=false,int col=BK);   // возвращает ширину
void textR(int xr,int y,const str&s,int sz,bool b=false,int col=BK);
void textC(int x,int w,int y,const str&s,int sz,bool b=false,int col=BK);
str fit(const str&s,int w,int sz,bool b=false);
strs wrap(const str&s,int w,int sz,bool b=false,int maxl=0);
int para(int x,int y,int w,const str&s,int sz,bool b=false,int maxl=0,int col=BK,int lh=0);
inline int lhOf(int sz){return sz*125/100;}
void frame(int x,int y,int w,int h,int t,int col=BK);
void btn(int x,int y,int w,int h,const str&s,Fn f,int style=0,int sz=38);
void check(int x,int y,int s,bool on);
void icon(int id,int x,int y,int s);
void header(const str&title,const str&right="",Fn rf=Fn(),int kind=0); // kind: пока идёт такая загрузка, кнопка становится «Стоп»
void pager(int pg,int n,Scr*s,const str&a="",Fn fa=Fn(),const str&b="",Fn fb=Fn());
void toast(const str&s);
void stage(const char*s); void watch(int sec); void guardInit(const str&dir,const str&root); str guardStarted(); bool isStarted();
// короткая загрузка для открытого экрана: отменяется, если с него уйти
void load(const std::vector<Req>&r,const str&label,std::function<void(std::vector<Resp>&)>done);
// обновление в фоне: программой можно пользоваться
enum{J_WX=1,J_NEWS=2}; bool background(int kind,const std::vector<Req>&r); bool busy(int kind); void stopJob(int kind); bool ensureNet(); void wxRefresh(bool quiet); void newsRefresh(int mask);
bool online();
// настройки
int cfgI(const str&k,int def); str cfgS(const str&k,const str&def=""); void cfgSet(const str&k,const str&v); void cfgSet(const str&k,int v);
extern str DIR_;
// читалка длинного текста
struct Blk{str s;int k;}; enum{BODY,HEAD,SMALL,TITLE,RULE,ITEM};
struct TextScr:Scr{str title;std::vector<Blk>b;str act;Fn fact;int pg=0;struct Ln{str s;int sz;bool b;int col,x,y;int rule;};std::vector<std::vector<Ln>>pages;int laid=0;
  TextScr(const str&t):title(t){} void lay(); void draw()override; void page(int d)override;};
// экраны
Scr*mkErrors(); Scr*mkNews(); Scr*mkWeather(); Scr*mkFacts(); Scr*mkSettings();Scr*mkNetTest();
struct WxShort{bool ok;int icon;str temp,feels,desc,line,upd;bool old;}; WxShort wxShort(); std::vector<Req>wxReqs(); bool wxTake(Resp&r); str wxFin(); time_t wxTime();
int newsUnread(); time_t newsTime(); std::vector<Req>newsReqs(int mask); void newsBegin(); void newsTake(Resp&r); str newsFin(); int newsMask();
str dayFact(); int errCount(); void factsInit();
enum{I_ERR=11,I_NEWS,I_FACT,I_GEAR};
