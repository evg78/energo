// Загрузка в фоне: один рабочий поток, curl_multi, общая очередь с приоритетами.
// На книге curl и mbedTLS вшиты в программу (KB_STATIC); набор сертификатов Mozilla разбирается один раз на всех.
#ifdef KB_STATIC
#define CURL_STATICLIB
#endif
#include "util.h"
#include "data.h"
#include <curl/curl.h>
#include <pthread.h>
#include <dlfcn.h>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <deque>
#include <set>
#include <algorithm>
#ifdef KB_STATIC
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#endif
namespace net{
struct Lock{pthread_mutex_t&m;Lock(pthread_mutex_t&x):m(x){pthread_mutex_lock(&m);}~Lock(){pthread_mutex_unlock(&m);}};
static pthread_mutex_t mx=PTHREAD_MUTEX_INITIALIZER;
struct Q{Req r;int job;long n;};static std::vector<Q>queue_;static std::deque<Resp>ready;static std::set<int>dead;static bool running=false,quit=false;static long seq=0;
static str ca;static void*lib=0;static str libErr;static bool inited=false;
#define FL F(curl_global_init)F(curl_easy_init)F(curl_easy_setopt)F(curl_easy_cleanup)F(curl_easy_getinfo)F(curl_easy_strerror)F(curl_multi_init)F(curl_multi_setopt)F(curl_multi_add_handle)F(curl_multi_remove_handle)F(curl_multi_perform)F(curl_multi_wait)F(curl_multi_info_read)F(curl_multi_cleanup)F(curl_version)F(curl_slist_append)F(curl_slist_free_all)
#define F(n) static decltype(&n) p_##n;
FL
#undef F
#ifdef KB_STATIC
static bool load(){if(lib)return true;
#define F(n) p_##n=&n;
  FL
#undef F
  lib=(void*)1;return true;}
static mbedtls_x509_crt chain;static bool chainOk=false;
static CURLcode sslcb(CURL*,void*cfg,void*){mbedtls_ssl_conf_ca_chain((mbedtls_ssl_config*)cfg,&chain,0);return CURLE_OK;}
#else
static bool load(){if(lib)return true;for(auto n:{"libcurl.so.4","libcurl.so"}){lib=dlopen(n,RTLD_NOW|RTLD_GLOBAL);if(lib)break;}if(!lib){const char*e=dlerror();libErr=e?e:"libcurl не найдена";return false;}
  bool ok=true;
#define F(n) p_##n=(decltype(p_##n))dlsym(lib,#n);ok=ok&&p_##n;
  FL
#undef F
  if(!ok){libErr="в libcurl нет нужных функций";lib=0;}return ok;}
#endif
void init(const str&){}
static void once(){if(inited)return;p_curl_global_init(CURL_GLOBAL_DEFAULT);inited=true;const char*e=getenv("KB_CA");if(e)readf(e,ca);else ca=inflateBuf(d_ca,z_ca,r_ca);
#ifdef KB_STATIC
  mbedtls_x509_crt_init(&chain);chainOk=mbedtls_x509_crt_parse(&chain,(const unsigned char*)ca.c_str(),ca.size()+1)>=0&&chain.version;ca.clear();
#endif
}
str info(){if(!load())return libErr;return p_curl_version();}
struct X{Req r;int job;str body;CURL*h;char eb[CURL_ERROR_SIZE];};
static size_t wr(char*p,size_t s,size_t n,void*u){X*x=(X*)u;if(x->body.size()+s*n>6u<<20)return 0;x->body.append(p,s*n);return s*n;}
static str human(CURLcode c,const char*eb){switch(c){case CURLE_COULDNT_RESOLVE_HOST:return "адрес сайта не найден (нет интернета?)";case CURLE_COULDNT_CONNECT:return "сайт не отвечает";case CURLE_OPERATION_TIMEDOUT:return "сайт не ответил вовремя";case CURLE_PEER_FAILED_VERIFICATION:return "сертификат сайта не принят, проверьте дату и время на книге";case CURLE_SSL_CONNECT_ERROR:return "не удалось защищённое соединение";case CURLE_RECV_ERROR:case CURLE_SEND_ERROR:case CURLE_GOT_NOTHING:return "соединение оборвалось";default:return fmt("ошибка %d: %s",(int)c,eb&&*eb?eb:p_curl_easy_strerror(c));}}
static CURL*mkh(X*x,curl_slist*hd,const char*test){CURL*h=p_curl_easy_init();str u=x->r.url;if(test&&!strstr(u.c_str(),"githubusercontent")){size_t a=u.find("://")+3;unsigned hh=7;for(size_t i=a;i<u.size()&&u[i]!='/';i++)hh=hh*31+(unsigned char)u[i];u=fmt("http://127.0.0.%u:8099/",2+hh%250)+urlenc(u);}
#define O(o,v) p_curl_easy_setopt(h,o,v)
  O(CURLOPT_URL,u.c_str());O(CURLOPT_WRITEFUNCTION,wr);O(CURLOPT_WRITEDATA,x);O(CURLOPT_PRIVATE,x);O(CURLOPT_ERRORBUFFER,x->eb);O(CURLOPT_FOLLOWLOCATION,1L);O(CURLOPT_MAXREDIRS,6L);O(CURLOPT_NOSIGNAL,1L);
  O(CURLOPT_IPRESOLVE,(long)CURL_IPRESOLVE_V4);O(CURLOPT_CONNECTTIMEOUT,10L);O(CURLOPT_TIMEOUT,(long)x->r.to);O(CURLOPT_LOW_SPEED_LIMIT,30L);O(CURLOPT_LOW_SPEED_TIME,12L);O(CURLOPT_DNS_CACHE_TIMEOUT,600L);
  O(CURLOPT_QUICK_EXIT,1L);O(CURLOPT_ACCEPT_ENCODING,"");O(CURLOPT_HTTPHEADER,hd);
  O(CURLOPT_USERAGENT,x->r.plain?"Kombain/1.2 (PocketBook PB634; +https://github.com/evg78/energo)":"Mozilla/5.0 (Linux; PocketBook PB634) Kombain/1.2 (+https://github.com/evg78/energo)");
  O(CURLOPT_SSL_VERIFYPEER,1L);O(CURLOPT_SSL_VERIFYHOST,2L);
#ifdef KB_STATIC
  O(CURLOPT_SSL_CTX_FUNCTION,sslcb);
#else
  curl_blob b;b.data=(void*)ca.c_str();b.len=ca.size()+1;b.flags=CURL_BLOB_NOCOPY;O(CURLOPT_CAINFO_BLOB,&b);
#endif
#undef O
  return h;}
static void*work(void*){bool ok=load();if(ok)once();const char*test=getenv("KB_TEST");CURLM*m=ok?p_curl_multi_init():0;curl_slist*hd=ok?p_curl_slist_append(0,"Accept-Language: ru,en;q=0.5"):0;std::vector<std::unique_ptr<X>>on;const size_t PAR=6;if(m)p_curl_multi_setopt(m,CURLMOPT_MAX_HOST_CONNECTIONS,2L);
  for(;;){
    {Lock l(mx);if(quit){for(auto&x:on){p_curl_multi_remove_handle(m,x->h);p_curl_easy_cleanup(x->h);}on.clear();queue_.clear();}queue_.erase(std::remove_if(queue_.begin(),queue_.end(),[](const Q&q){return dead.count(q.job);}),queue_.end());
      if(!ok){for(auto&q:queue_){Resp r;r.tag=q.r.tag;r.job=q.job;r.url=q.r.url;r.err=libErr;ready.push_back(std::move(r));}queue_.clear();}
      for(size_t i=0;i<on.size();)if(dead.count(on[i]->job)){p_curl_multi_remove_handle(m,on[i]->h);p_curl_easy_cleanup(on[i]->h);on.erase(on.begin()+i);}else i++;
      while(on.size()<PAR&&!queue_.empty()){auto b=std::min_element(queue_.begin(),queue_.end(),[](const Q&a,const Q&c){return a.r.prio!=c.r.prio?a.r.prio<c.r.prio:a.n<c.n;});std::unique_ptr<X>x(new X);x->r=b->r;x->job=b->job;x->eb[0]=0;queue_.erase(b);x->h=mkh(x.get(),hd,test);p_curl_multi_add_handle(m,x->h);on.push_back(std::move(x));}
      if(on.empty()&&queue_.empty()){dead.clear();running=false;break;}}
    int run=0;p_curl_multi_perform(m,&run);CURLMsg*g;int left;
    while((g=p_curl_multi_info_read(m,&left))){if(g->msg!=CURLMSG_DONE)continue;CURL*h=g->easy_handle;CURLcode rc=g->data.result;for(size_t i=0;i<on.size();i++)if(on[i]->h==h){X*x=on[i].get();Resp q;q.tag=x->r.tag;q.job=x->job;q.url=x->r.url;long code=0;p_curl_easy_getinfo(h,CURLINFO_RESPONSE_CODE,&code);q.http=code;double a=0,b=0,c=0,d=0;p_curl_easy_getinfo(h,CURLINFO_NAMELOOKUP_TIME,&a);p_curl_easy_getinfo(h,CURLINFO_CONNECT_TIME,&b);p_curl_easy_getinfo(h,CURLINFO_APPCONNECT_TIME,&c);p_curl_easy_getinfo(h,CURLINFO_TOTAL_TIME,&d);q.dns=a*1000;q.con=b*1000;q.tls=c*1000;q.all=d*1000;
        bool again=rc!=CURLE_OK&&rc!=CURLE_PEER_FAILED_VERIFICATION&&rc!=CURLE_WRITE_ERROR&&x->r.retry>0;
        if(rc!=CURLE_OK)q.err=human(rc,x->eb);else if(code>=400){q.err=code==404?str("страница не найдена (404)"):code==403?str("сайт не пускает программу (403)"):code==429?str("сервис временно ограничил число запросов (429)"):fmt("сайт ответил ошибкой %ld",code);}else q.body.swap(x->body);
        Req rr=x->r;int job=x->job;p_curl_multi_remove_handle(m,h);p_curl_easy_cleanup(h);on.erase(on.begin()+i);Lock l(mx);if(again){rr.retry--;queue_.push_back({rr,job,seq++});}else ready.push_back(std::move(q));break;}}
    if(run){int nfd=0;p_curl_multi_wait(m,0,0,150,&nfd);if(!nfd){struct timespec ts={0,15000000};nanosleep(&ts,0);}}
  }
  if(m)p_curl_multi_cleanup(m);if(hd)p_curl_slist_free_all(hd);return 0;}
void submit(int job,const std::vector<Req>&r){Lock l(mx);if(quit)return;for(auto&x:r)queue_.push_back({x,job,seq++});if(running)return;running=true;pthread_t t;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);pthread_attr_setstacksize(&a,512*1024);if(pthread_create(&t,&a,work,0)!=0){running=false;for(auto&q:queue_){Resp z;z.tag=q.r.tag;z.job=q.job;z.err="не удалось запустить загрузку";ready.push_back(std::move(z));}queue_.clear();}pthread_attr_destroy(&a);}
void cancel(int job){Lock l(mx);if(running)dead.insert(job);for(size_t i=0;i<ready.size();)if(ready[i].job==job)ready.erase(ready.begin()+i);else i++;}
// перед выходом из программы дожидаемся остановки потока
bool shutdown(){{Lock l(mx);quit=true;}for(int i=0;i<60;i++){{Lock l(mx);if(!running)return true;}struct timespec ts={0,25000000};nanosleep(&ts,0);}return false;}
bool active(){Lock l(mx);return running||!ready.empty();}
void take(std::vector<Resp>&o,size_t n){Lock l(mx);while(!ready.empty()&&n--){o.push_back(std::move(ready.front()));ready.pop_front();}}
}
