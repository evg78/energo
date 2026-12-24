// Защита книги: если программа застряла или упала, она сама закрывается и пишет причину в журнал
#include "ui.h"
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <sys/resource.h>
#include <ucontext.h>
#include <unistd.h>
static char flagP[256],logP[256];static const char*volatile stg="запуск";static volatile bool started=false;static str prev;
static void put(int fd,const char*s){ssize_t r=write(fd,s,strlen(s));(void)r;}
static void hex(int fd,unsigned long v){char b[20];int i=19;b[i]=0;do{b[--i]="0123456789abcdef"[v&15];v>>=4;}while(v&&i);put(fd,"0x");put(fd,b+i);}
static void die(int sig,siginfo_t*si,void*uc){(void)uc;for(const char*p:{logP,flagP}){int fd=open(p,O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd<0)continue;put(fd,sig==SIGALRM?"зависание":sig==SIGSEGV?"сбой памяти":sig==SIGABRT?"внутренняя ошибка":"сбой");put(fd,", этап: ");put(fd,stg);put(fd,", версия ");put(fd,VER);
#ifdef __arm__
    ucontext_t*u=(ucontext_t*)uc;put(fd,", код ");hex(fd,u->uc_mcontext.arm_pc);put(fd," ");hex(fd,u->uc_mcontext.arm_lr);
#endif
    if(sig!=SIGALRM&&si){put(fd," ");hex(fd,(unsigned long)si->si_addr);}put(fd,"\n");fsync(fd);close(fd);}
  _exit(1);}
void stage(const char*s){stg=s;}
void watch(int sec){alarm(sec);}
void guardInit(const str&dir,const str&root){snprintf(flagP,sizeof flagP,"%s/start.txt",dir.c_str());snprintf(logP,sizeof logP,"%s/kombain_log.txt",root.c_str());str s;if(readf(flagP,s))prev=trim(s);
  int fd=open(flagP,O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd>=0){put(fd,"запуск не завершился, версия ");put(fd,VER);put(fd,"\n");fsync(fd);close(fd);}
#ifdef __arm__
  struct rlimit r={350u<<20,350u<<20};setrlimit(RLIMIT_AS,&r); // не даём съесть всю память книги
#endif
  struct sigaction a;memset(&a,0,sizeof a);a.sa_sigaction=die;a.sa_flags=SA_SIGINFO;for(int g:{SIGALRM,SIGSEGV,SIGBUS,SIGFPE,SIGABRT})sigaction(g,&a,0);}
// первый экран показан: запуск удался
str guardStarted(){if(started)return "";started=true;unlink(flagP);str p=prev;prev.clear();return p;}
bool isStarted(){return started;}
