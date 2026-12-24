// Загрузка: curl_multi в одном рабочем потоке. На книге curl и mbedTLS вшиты в программу (KB_STATIC), сертификаты — набор Mozilla из памяти.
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
namespace net{
static pthread_mutex_t mx=PTHREAD_MUTEX_INITIALIZER;static std::vector<Resp>ready;static std::vector<Req>queue_;static volatile bool act=false,stop=false;static volatile int nd=0,nt=0;static str ca;static void*lib=0;static str libErr;static bool inited=false;
#define F(n) static decltype(&n) p_##n;
F(curl_global_init)F(curl_easy_init)F(curl_easy_setopt)F(curl_easy_cleanup)F(curl_easy_getinfo)F(curl_easy_strerror)F(curl_multi_init)F(curl_multi_add_handle)F(curl_multi_remove_handle)F(curl_multi_perform)F(curl_multi_wait)F(curl_multi_info_read)F(curl_multi_cleanup)F(curl_version)
F(curl_slist_append)F(curl_slist_free_all)
#undef F
#ifdef KB_STATIC
static bool load(){if(lib)return true;
#define F(n) p_##n=&n;
  F(curl_global_init)F(curl_easy_init)F(curl_easy_setopt)F(curl_easy_cleanup)F(curl_easy_getinfo)F(curl_easy_strerror)F(curl_multi_init)F(curl_multi_add_handle)F(curl_multi_remove_handle)F(curl_multi_perform)F(curl_multi_wait)F(curl_multi_info_read)F(curl_multi_cleanup)F(curl_version)F(curl_slist_append)F(curl_slist_free_all)
#undef F
  lib=(void*)1;return true;}
#else
static bool load(){if(lib)return true;for(auto n:{"libcurl.so.4","libcurl.so"}){lib=dlopen(n,RTLD_NOW|RTLD_GLOBAL);if(lib)break;}if(!lib){const char*e=dlerror();libErr=e?e:"libcurl не найдена";return false;}
  bool ok=true;
#define F(n) p_##n=(decltype(p_##n))dlsym(lib,#n);ok=ok&&p_##n;
  F(curl_global_init)F(curl_easy_init)F(curl_easy_setopt)F(curl_easy_cleanup)F(curl_easy_getinfo)F(curl_easy_strerror)F(curl_multi_init)F(curl_multi_add_handle)F(curl_multi_remove_handle)F(curl_multi_perform)F(curl_multi_wait)F(curl_multi_info_read)F(curl_multi_cleanup)F(curl_version)F(curl_slist_append)F(curl_slist_free_all)
#undef F
  if(!ok){libErr="в libcurl нет нужных функций";lib=0;}return ok;}
#endif
void init(const str&){}
static void needCa(){if(!ca.empty())return;const char*e=getenv("KB_CA");if(e)readf(e,ca);else ca=inflateBuf(d_ca,z_ca,r_ca);}
str info(){if(!load())return libErr;return p_curl_version();}
struct X{Req r;str body;CURL*h;char eb[CURL_ERROR_SIZE];};
static size_t wr(char*p,size_t s,size_t n,void*u){X*x=(X*)u;if(x->body.size()+s*n>8u<<20)return 0;x->body.append(p,s*n);return s*n;}
static str human(CURLcode c,const char*eb){switch(c){case CURLE_COULDNT_RESOLVE_HOST:return "сайт не найден (нет интернета?)";case CURLE_COULDNT_CONNECT:return "сайт не отвечает";case CURLE_OPERATION_TIMEDOUT:return "слишком долго, превышено время";case CURLE_PEER_FAILED_VERIFICATION:return "сертификат сайта не принят, проверьте дату и время на книге";case CURLE_SSL_CONNECT_ERROR:return "не удалось защищённое соединение";default:return fmt("ошибка %d: %s",(int)c,eb&&*eb?eb:p_curl_easy_strerror(c));}}
static void push(Resp&&r){pthread_mutex_lock(&mx);ready.push_back(std::move(r));nd++;pthread_mutex_unlock(&mx);}
static void*work(void*){
  if(!load()){for(auto&r:queue_){Resp q;q.tag=r.tag;q.url=r.url;q.http=0;q.err=libErr;push(std::move(q));}act=false;return 0;}
  if(!inited){p_curl_global_init(CURL_GLOBAL_DEFAULT);inited=true;}
  needCa();curl_blob blob;blob.data=(void*)ca.c_str();blob.len=ca.size()+1;blob.flags=CURL_BLOB_NOCOPY;const char*test=getenv("KB_TEST");CURLM*m=p_curl_multi_init();std::vector<std::unique_ptr<X>>on;size_t next=0;const size_t PAR=4;
  curl_slist*hd=p_curl_slist_append(0,"Accept-Language: ru,en;q=0.5");
  while(!stop&&(next<queue_.size()||!on.empty())){
    while(on.size()<PAR&&next<queue_.size()){std::unique_ptr<X>x(new X);x->r=queue_[next++];x->eb[0]=0;x->h=p_curl_easy_init();CURL*h=x->h;str u=x->r.url;if(test&&!strstr(u.c_str(),"githubusercontent"))u=str(test)+urlenc(u);
      p_curl_easy_setopt(h,CURLOPT_URL,u.c_str());p_curl_easy_setopt(h,CURLOPT_WRITEFUNCTION,wr);p_curl_easy_setopt(h,CURLOPT_WRITEDATA,x.get());p_curl_easy_setopt(h,CURLOPT_PRIVATE,x.get());p_curl_easy_setopt(h,CURLOPT_ERRORBUFFER,x->eb);
      p_curl_easy_setopt(h,CURLOPT_FOLLOWLOCATION,1L);p_curl_easy_setopt(h,CURLOPT_MAXREDIRS,6L);p_curl_easy_setopt(h,CURLOPT_NOSIGNAL,1L);p_curl_easy_setopt(h,CURLOPT_CONNECTTIMEOUT,20L);p_curl_easy_setopt(h,CURLOPT_TIMEOUT,60L);p_curl_easy_setopt(h,CURLOPT_ACCEPT_ENCODING,"");p_curl_easy_setopt(h,CURLOPT_HTTPHEADER,hd);
      p_curl_easy_setopt(h,CURLOPT_USERAGENT,"Mozilla/5.0 (Linux; PocketBook PB634) Kombain/1.0 (+https://github.com/evg78/energo)");p_curl_easy_setopt(h,CURLOPT_CAINFO_BLOB,&blob);p_curl_easy_setopt(h,CURLOPT_SSL_VERIFYPEER,1L);p_curl_easy_setopt(h,CURLOPT_SSL_VERIFYHOST,2L);
      p_curl_multi_add_handle(m,h);on.push_back(std::move(x));}
    int run=0;p_curl_multi_perform(m,&run);CURLMsg*g;int left;
    while((g=p_curl_multi_info_read(m,&left))){if(g->msg!=CURLMSG_DONE)continue;CURL*h=g->easy_handle;CURLcode rc=g->data.result;for(size_t i=0;i<on.size();i++)if(on[i]->h==h){X*x=on[i].get();Resp q;q.tag=x->r.tag;q.url=x->r.url;long code=0;p_curl_easy_getinfo(h,CURLINFO_RESPONSE_CODE,&code);q.http=code;if(rc!=CURLE_OK)q.err=human(rc,x->eb);else if(code>=400)q.err=code==404?str("страница не найдена (404)"):code==403?str("сайт не пускает (403)"):fmt("сайт ответил ошибкой %ld",code);else q.body.swap(x->body);p_curl_multi_remove_handle(m,h);p_curl_easy_cleanup(h);on.erase(on.begin()+i);push(std::move(q));break;}}
    if(run){int nfd=0;p_curl_multi_wait(m,0,0,250,&nfd);if(!nfd){struct timespec ts={0,20000000};nanosleep(&ts,0);}}
  }
  for(auto&x:on){p_curl_multi_remove_handle(m,x->h);p_curl_easy_cleanup(x->h);}
  p_curl_multi_cleanup(m);p_curl_slist_free_all(hd);act=false;return 0;}
void start(const std::vector<Req>&r){if(act)return;queue_=r;pthread_mutex_lock(&mx);ready.clear();nd=0;nt=r.size();pthread_mutex_unlock(&mx);stop=false;act=true;pthread_t t;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);pthread_attr_setstacksize(&a,512*1024);if(pthread_create(&t,&a,work,0)!=0){act=false;for(auto&x:r){Resp q;q.tag=x.tag;q.url=x.url;q.http=0;q.err="не удалось запустить загрузку";push(std::move(q));}}}
bool active(){return act;}void cancel(){stop=true;}int done(){return nd;}int total(){return nt;}
void take(std::vector<Resp>&o){pthread_mutex_lock(&mx);o.swap(ready);ready.clear();pthread_mutex_unlock(&mx);}
}
