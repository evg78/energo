#include "inkview.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>
#include <vector>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
static unsigned char fb[1448][1072];static FT_Library L;static std::map<std::string,FT_Face>F;static const ifont*cf;static int cc;static bool quit=false;static int nf=0,np=0,oob=0;
static long now(){timeval t;gettimeofday(&t,0);return t.tv_sec*1000L+t.tv_usec/1000;}
static void P(int x,int y,int c,int a=255){if(x<0||y<0||x>=1072||y>=1448){oob++;return;}int g=((c>>16&255)*30+(c>>8&255)*59+(c&255)*11)/100;fb[y][x]=(fb[y][x]*(255-a)+g*a)/255;}
extern "C"{
int ScreenWidth(){return 1072;}int ScreenHeight(){return 1448;}
ifont*OpenFont(const char*n,int s,int){ifont*f=new ifont;f->name=strdup(n);f->size=s;std::string p=getenv("KB_FONTS")?getenv("KB_FONTS"):"/usr/share/fonts/truetype/liberation";p+=std::string("/")+n+(strstr(n,"-")?"":"-Regular")+".ttf";if(!F.count(p)){FT_Face a=0;if(FT_New_Face(L,p.c_str(),0,&a)){fprintf(stderr,"font %s\n",p.c_str());exit(2);}F[p]=a;}f->fd=F[p];return f;}
void CloseFont(ifont*f){delete f;}void SetFont(const ifont*f,int c){cf=f;cc=c;}
static int run(int x,int y,const char*s,bool d){FT_Face f=(FT_Face)cf->fd;FT_Set_Pixel_Sizes(f,0,cf->size);int base=y+(int)(f->ascender*(long)cf->size/f->units_per_EM);int x0=x;const unsigned char*p=(const unsigned char*)s;while(*p){unsigned u=*p++;if(u>=0xF0){u=(u&7)<<18|(p[0]&63)<<12|(p[1]&63)<<6|(p[2]&63);p+=3;}else if(u>=0xE0){u=(u&15)<<12|(p[0]&63)<<6|(p[1]&63);p+=2;}else if(u>=0xC0){u=(u&31)<<6|(p[0]&63);p++;}
  if(d&&!FT_Get_Char_Index(f,u))fprintf(stderr,"НЕТ ГЛИФА U+%04X в: %s\n",u,s);
  if(FT_Load_Char(f,u,d?FT_LOAD_RENDER:FT_LOAD_DEFAULT))continue;FT_GlyphSlot g=f->glyph;if(d)for(unsigned r=0;r<g->bitmap.rows;r++)for(unsigned c=0;c<g->bitmap.width;c++){int a=g->bitmap.buffer[r*g->bitmap.pitch+c];if(a)P(x+g->bitmap_left+c,base-g->bitmap_top+r,cc,a);}x+=g->advance.x>>6;}return x-x0;}
void DrawString(int x,int y,const char*s){int o=oob;run(x,y,s,true);if(oob>o)fprintf(stderr,"ЗА КРАЕМ (%d,%d,%d): %s\n",x,y,cf->size,s);}int StringWidth(const char*s){return run(0,0,s,false);}
void FillArea(int x,int y,int w,int h,int c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)P(i,j,c);}
void DrawLine(int a,int b,int c,int d,int k){int n=std::max(abs(c-a),abs(d-b));for(int i=0;i<=n;i++)P(n?a+(c-a)*i/n:a,n?b+(d-b)*i/n:b,k);}
void ClearScreen(){memset(fb,255,sizeof fb);}void FullUpdate(){nf++;}void PartialUpdate(int,int,int,int){np++;}
int NetMgrPing(void){return 0;}int QueryNetwork(){return getenv("KB_OFF")?0:NET_CONNECTED;}int NetConnect2(const char*,int){return -11;}void iv_sleepmode(int){}
struct Tm{iv_timerproc f;long t;};static std::vector<Tm>T;void ClearTimer(iv_timerproc f){for(size_t i=0;i<T.size();)if(T[i].f==f)T.erase(T.begin()+i);else i++;}void SetHardTimer(const char*,iv_timerproc f,int ms){ClearTimer(f);T.push_back({f,now()+ms});}void SetWeakTimer(const char*n,iv_timerproc f,int ms){SetHardTimer(n,f,ms);}
int GetBatteryPower(){return 78;}char*GetDeviceModel(){return (char*)"PB634";}char*GetSoftwareVersion(){return (char*)"U634.6.10.3425";}void CloseApp(){quit=true;}
static std::string kbt;static iv_keyboardhandler kh;static char*kb_;void OpenKeyboard(const char*,char*b,int,int,iv_keyboardhandler h){kh=h;kb_=b;}
static void wait_(long ms){long e=now()+ms;while(now()<e){for(size_t i=0;i<T.size();i++)if(T[i].t<=now()){iv_timerproc f=T[i].f;T.erase(T.begin()+i);f();break;}usleep(5000);}}
void InkViewMain(iv_handler h){FT_Init_FreeType(&L);h(EVT_INIT,0,0);h(EVT_SHOW,0,0);char ln[512];while(!quit&&fgets(ln,512,stdin)){char c[32]="",a[400]="";sscanf(ln,"%31s %399[^\n]",c,a);int x=0,y=0;sscanf(a,"%d %d",&x,&y);int f0=nf,p0=np;long t0=now();
  if(!strcmp(c,"tap")){h(EVT_POINTERDOWN,x,y);h(EVT_POINTERUP,x,y);}else if(!strcmp(c,"swl")){h(EVT_POINTERDOWN,800,700);h(EVT_POINTERUP,300,710);}else if(!strcmp(c,"swr")){h(EVT_POINTERDOWN,300,700);h(EVT_POINTERUP,800,710);}else if(!strcmp(c,"key")){h(EVT_KEYPRESS,x,0);h(EVT_KEYRELEASE,x,0);}else if(!strcmp(c,"wait"))wait_(x);else if(!strcmp(c,"type")){if(kh){strcpy(kb_,a);auto k=kh;kh=0;k(kb_);}}else if(!strcmp(c,"shot")){FILE*o=fopen(a,"wb");fprintf(o,"P5 1072 1448 255\n");fwrite(fb,1,sizeof fb,o);fclose(o);}
  if(strcmp(c,"shot"))fprintf(stderr,"%-5s %-20s обновлений: полных %d, частичных %d, %ld мс\n",c,a,nf-f0,np-p0,now()-t0);}h(EVT_EXIT,0,0);}
}
