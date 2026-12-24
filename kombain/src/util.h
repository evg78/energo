#pragma once
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <cstdint>
#include <ctime>
typedef std::string str; typedef std::vector<std::string> strs;
// ---- текст
str low(const str&s);                         // нижний регистр, ё→е
str trim(const str&s);
bool has(const str&s,const char*sub);
strs split(const str&s,char c);
str repl(str s,const str&a,const str&b);
str fmt(const char*f,...);
size_t ulen(const str&s);                     // длина в символах
str entities(const str&s);                    // &amp; → &
str htmlText(const str&html);                 // теги → абзацы через \n
str articleText(const str&page);              // основной текст страницы новости
str urlenc(const str&s); str urldec(const str&s);
// ---- время (всё показываем по Навои, UTC+5)
const int TZ=5*3600;
struct DT{int y,m,d,h,mi,wd;};
DT dt(time_t t); time_t mk(int y,int m,int d,int h,int mi);  // mk: местное → UTC
time_t rfcDate(const str&s);
extern const char*MON[13],*MONS[13],*WD[7],*WDS[7];
str ago(time_t t); str dmy(time_t t,bool withTime=true);
// ---- файлы
bool readf(const str&p,str&out); bool writef(const str&p,const str&d);
str sha256(const str&d);
str inflateBuf(const unsigned char*p,size_t n,size_t raw);
// ---- JSON
struct J{ enum T{NUL,BOOL,NUM,STR,ARR,OBJ}t=NUL; double n=0; str s; std::vector<J>a; std::vector<std::pair<str,J>>o;
  const J&operator[](const char*k)const; const J&operator[](size_t i)const; const J&operator[](int i)const{return i<0?(*this)[(size_t)-1]:(*this)[(size_t)i];} size_t size()const{return t==ARR?a.size():o.size();}
  bool num()const{return t==NUM;} double d(double def=0)const{return t==NUM?n:def;} explicit operator bool()const{return t!=NUL;} };
bool parseJ(const str&s,J&out);
// ---- сеть
struct Req{str url;int tag;}; struct Resp{int tag;str url,body,err;int http;};
namespace net{ void start(const std::vector<Req>&r); bool active(); void cancel(); void take(std::vector<Resp>&out); int done(); int total(); void init(const str&dir); str info(); }
