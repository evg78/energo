#include "util.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <zlib.h>
#include <unistd.h>
using std::min; using std::max;
str low(const str&s){str r;r.reserve(s.size());for(size_t i=0;i<s.size();){unsigned char c=s[i];
  if(c<0x80){r+=(c>='A'&&c<='Z')?char(c+32):char(c);i++;}
  else if(c==0xD0&&i+1<s.size()){unsigned char d=s[i+1];if(d==0x81){r+="\xD0\xB5";}else if(d>=0x90&&d<=0x9F){r+='\xD0';r+=char(d+0x20);}else if(d>=0xA0&&d<=0xAF){r+='\xD1';r+=char(d-0x20);}else{r+=char(c);r+=char(d);}i+=2;}
  else if(c==0xD1&&i+1<s.size()){unsigned char d=s[i+1];if(d==0x91)r+="\xD0\xB5";else{r+=char(c);r+=char(d);}i+=2;}
  else{r+=char(c);i++;}}return r;}
str trim(const str&s){size_t a=0,b=s.size();while(a<b&&(unsigned char)s[a]<=32)a++;while(b>a&&(unsigned char)s[b-1]<=32)b--;return s.substr(a,b-a);}
bool has(const str&s,const char*sub){return s.find(sub)!=str::npos;}
strs split(const str&s,char c){strs v;size_t p=0;for(;;){size_t q=s.find(c,p);if(q==str::npos){v.push_back(s.substr(p));return v;}v.push_back(s.substr(p,q-p));p=q+1;}}
str repl(str s,const str&a,const str&b){size_t p=0;while((p=s.find(a,p))!=str::npos){s.replace(p,a.size(),b);p+=b.size();}return s;}
str fmt(const char*f,...){char b[2048];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);return b;}
size_t ulen(const str&s){size_t n=0;for(unsigned char c:s)if((c&0xC0)!=0x80)n++;return n;}
static void putu(str&r,unsigned u){if(u<0x80)r+=char(u);else if(u<0x800){r+=char(0xC0|u>>6);r+=char(0x80|(u&63));}else if(u<0x10000){r+=char(0xE0|u>>12);r+=char(0x80|(u>>6&63));r+=char(0x80|(u&63));}else if(u<0x110000){r+=char(0xF0|u>>18);r+=char(0x80|(u>>12&63));r+=char(0x80|(u>>6&63));r+=char(0x80|(u&63));}}
str entities(const str&s){static const struct{const char*n;const char*v;}E[]={{"amp","&"},{"lt","<"},{"gt",">"},{"quot","\""},{"apos","'"},{"nbsp"," "},{"mdash","—"},{"ndash","–"},{"laquo","«"},{"raquo","»"},{"hellip","…"},{"ldquo","“"},{"rdquo","”"},{"lsquo","‘"},{"rsquo","’"},{"bdquo","„"},{"middot","·"},{"bull","•"},{"deg","°"},{"minus","−"},{"times","×"},{"copy","©"},{"euro","€"},{"shy",""},{"thinsp"," "},{"ensp"," "},{"emsp"," "},{"sup2","²"},{"sup3","³"},{"frac12","½"},{"plusmn","±"},{"rarr","→"},{"larr","←"},{"reg","®"},{"trade","™"},{"zwnj",""},{"zwj",""}};
  str r;r.reserve(s.size());for(size_t i=0;i<s.size();i++){if(s[i]!='&'){r+=s[i];continue;}size_t e=s.find(';',i);if(e==str::npos||e-i>10||e==i+1){r+='&';continue;}str n=s.substr(i+1,e-i-1);
    if(n[0]=='#'){unsigned u=(n[1]=='x'||n[1]=='X')?strtoul(n.c_str()+2,0,16):strtoul(n.c_str()+1,0,10);if(u==160||u==0x202F||u==0x2009)u=32;if(u!=0xAD&&u!=0x200B)putu(r,u);i=e;continue;}
    bool ok=false;for(auto&x:E)if(n==x.n){r+=x.v;ok=true;break;}if(ok)i=e;else r+='&';}
  return r;}
// чистка пробелов: NBSP, мягкие переносы, эмодзи и прочее, чего нет в шрифте читалки
static str clean(const str&s){str r;r.reserve(s.size());bool sp=true;for(size_t i=0;i<s.size();){unsigned char c=s[i];
  if(c==0xC2&&i+1<s.size()&&(unsigned char)s[i+1]==0xA0){i+=2;if(!sp){r+=' ';sp=true;}continue;}
  if(c==0xC2&&i+1<s.size()&&(unsigned char)s[i+1]==0xAD){i+=2;continue;}
  if(c==0xE2&&i+2<s.size()&&(unsigned char)s[i+1]==0x80){unsigned char d=s[i+2];if(d==0x91||d==0x90){r+='-';sp=false;i+=3;continue;}if(d>=0x8B&&d<=0x8F){i+=3;continue;}if(d<=0x8A||d==0xAF){i+=3;if(!sp){r+=' ';sp=true;}continue;}}
  if(c==0xEF&&i+2<s.size()&&(unsigned char)s[i+1]==0xB8){i+=3;continue;}
  if(c>=0xF0){i+=4;continue;}
  if(c==0xCC||(c==0xCD&&i+1<s.size()&&(unsigned char)s[i+1]<0xB0)){i+=2;continue;} // знаки ударения
  if(c=='\n'){while(!r.empty()&&r.back()==' ')r.pop_back();if(!r.empty()&&r.back()!='\n')r+='\n';sp=true;i++;continue;}
  if(c<=32){if(!sp){r+=' ';sp=true;}i++;continue;}
  r+=char(c);sp=false;i++;}
  return trim(r);}
static bool isBlock(const str&t){static const char*B[]={"p","div","br","li","h1","h2","h3","h4","h5","tr","ul","ol","blockquote","section","article","figure","figcaption","table","dd","dt"};for(auto b:B)if(t==b)return true;return false;}
struct Tag{str name;bool close;size_t a,b;};
static bool nextTag(const str&h,size_t from,Tag&t){for(;;){size_t p=h.find('<',from);if(p==str::npos)return false;
  if(h.compare(p,4,"<!--")==0){size_t e=h.find("-->",p);if(e==str::npos)return false;t.name="!--";t.close=false;t.a=p;t.b=e+3;return true;}
  size_t q=p+1;bool cl=false;if(q<h.size()&&h[q]=='/'){cl=true;q++;}if(q>=h.size())return false;if(!isalpha((unsigned char)h[q])&&h[q]!='!'&&h[q]!='?'){from=p+1;continue;}
  size_t n=q;while(n<h.size()&&(isalnum((unsigned char)h[n])||h[n]=='!'||h[n]=='-'||h[n]=='?'||h[n]==':'))n++;
  size_t e=n;char qu=0;while(e<h.size()){char c=h[e];if(qu){if(c==qu)qu=0;}else if(c=='"'||c=='\'')qu=c;else if(c=='>')break;e++;}
  if(e>=h.size()){e=h.find('>',n);if(e==str::npos)return false;}
  t.name=low(h.substr(q,n-q));t.close=cl;t.a=p;t.b=e+1;return true;}}
static bool skipTag(const str&n){return n=="script"||n=="style"||n=="noscript"||n=="svg"||n=="iframe"||n=="template"||n=="head"||n=="button"||n=="select"||n=="form";}
str htmlText(const str&h){str r;size_t p=0;Tag t;while(nextTag(h,p,t)){r.append(h,p,t.a-p);p=t.b;if(skipTag(t.name)&&!t.close){str end="</"+t.name;size_t q=p;for(;;){q=h.find("</",q);if(q==str::npos)break;if(strncasecmp(h.c_str()+q,end.c_str(),end.size())==0)break;q+=2;}if(q==str::npos)break;p=q;continue;}if(isBlock(t.name))r+='\n';}
  if(p<h.size())r.append(h,p,str::npos);
  // переводы строк внутри исходника — просто пробелы; абзацы дают только теги
  return clean(entities(r));}
static str flat(str s){for(auto&c:s)if(c=='\n'||c=='\r'||c=='\t')c=' ';return s;}
str articleText(const str&h0){
  // 1) ищем блок, в котором прямо лежит больше всего длинных абзацев
  str h=flat(h0);size_t p=0;Tag t;std::vector<int>st;st.push_back(0);std::vector<long>score(1,0);struct P{int c;str s;bool head;};std::vector<P>ps;int skip=0;str skipName;size_t start=0;str cur;bool inb=false;str bn;
  auto flush=[&](size_t e){if(inb){str x=clean(entities(cur));if(!x.empty()){bool hd=bn[0]=='h';ps.push_back({st.back(),x,hd});size_t n=ulen(x);if(!hd&&n>=40)score[st.back()]+=n;}}inb=false;cur.clear();(void)e;};
  while(nextTag(h,p,t)){
    if(skip){if(t.name==skipName){skip+=t.close?-1:(h[t.b-2]=='/'?0:1);}p=t.b;start=p;continue;}
    if(inb)cur.append(h,p,t.a-p);
    p=t.b;bool self=h[t.b-2]=='/';const str&n=t.name;
    if(!t.close&&!self&&(skipTag(n)||n=="nav"||n=="footer"||n=="aside"||n=="header"||n=="figure")&&n!="head"&&n!="form"&&n!="button"){
      if(n=="header"){} else {skip=1;skipName=n;if(n=="script"||n=="style"||n=="noscript"){size_t q=p;str end="</"+n;for(;;){q=h.find("</",q);if(q==str::npos)break;if(strncasecmp(h.c_str()+q,end.c_str(),end.size())==0)break;q+=2;}if(q==str::npos)break;p=q;}continue;}}
    if(n=="p"||n=="h2"||n=="h3"||n=="li"||n=="blockquote"){flush(p);if(!t.close){inb=true;bn=n;start=p;}continue;}
    if(n=="br"){if(inb)cur+=' ';continue;}
    if(n=="div"||n=="section"||n=="article"||n=="main"||n=="ul"||n=="ol"){bool list=n[0]=='u'||n[0]=='o';if(list){flush(p);continue;}flush(p);if(!t.close){score.push_back(0);st.push_back(score.size()-1);}else if(st.size()>1)st.pop_back();continue;}
  }
  int best=0;for(size_t i=1;i<score.size();i++)if(score[i]>score[best])best=i;
  str out;for(auto&x:ps)if(x.c==best){if(x.head&&ulen(x.s)>160)continue;out+=x.s+"\n";}
  out=trim(out);
  // 2) запасной путь: articleBody в разметке JSON-LD
  size_t b=h0.find("\"articleBody\"");if(b!=str::npos){b=h0.find('"',h0.find(':',b));if(b!=str::npos){size_t e=b+1;while(e<h0.size()&&h0[e]!='"'){if(h0[e]=='\\')e++;e++;}J j;if(e<h0.size()&&parseJ(h0.substr(b,e-b+1),j)){str x=htmlText(j.s);str y;for(auto&l:split(j.s,'\n')){str z=htmlText(l);if(!z.empty())y+=z+"\n";}y=trim(y);if(ulen(y)>ulen(out)*13/10)out=y;(void)x;}}}
  return out;}
str urlenc(const str&s){static const char*H="0123456789ABCDEF";str r;for(unsigned char c:s){if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~')r+=char(c);else{r+='%';r+=H[c>>4];r+=H[c&15];}}return r;}
str urldec(const str&s){str r;for(size_t i=0;i<s.size();i++){if(s[i]=='%'&&i+2<s.size()){r+=char(strtoul(s.substr(i+1,2).c_str(),0,16));i+=2;}else r+=s[i];}return r;}
// ---- время
static long days(int y,int m,int d){y-=m<=2;long e=(y>=0?y:y-399)/400;unsigned yo=y-e*400,doy=(153*(m+(m>2?-3:9))+2)/5+d-1,doe=yo*365+yo/4-yo/100+doy;return e*146097+(long)doe-719468;}
DT dt(time_t t0){long t=(long)t0+TZ;long z=t>=0?t/86400:-((86399-t)/86400);long s=t-z*86400;DT r;r.h=s/3600;r.mi=s%3600/60;r.wd=((z%7)+11)%7;z+=719468;long e=(z>=0?z:z-146096)/146097;unsigned doe=z-e*146097,yo=(doe-doe/1460+doe/36524-doe/146096)/365;long y=yo+e*400;unsigned doy=doe-(365*yo+yo/4-yo/100),mp=(5*doy+2)/153;r.d=doy-(153*mp+2)/5+1;r.m=mp<10?mp+3:mp-9;r.y=y+(r.m<=2);return r;}
time_t mk(int y,int m,int d,int h,int mi){return days(y,m,d)*86400L+h*3600L+mi*60L-TZ;}
const char*MON[13]={"","января","февраля","марта","апреля","мая","июня","июля","августа","сентября","октября","ноября","декабря"};
const char*MONS[13]={"","янв","фев","мар","апр","мая","июн","июл","авг","сен","окт","ноя","дек"};
const char*WD[7]={"воскресенье","понедельник","вторник","среда","четверг","пятница","суббота"},*WDS[7]={"вс","пн","вт","ср","чт","пт","сб"};
time_t rfcDate(const str&s0){str s=trim(s0);static const char*M="janfebmaraprmayjunjulaugsepoctnovdec";int d=0,y=0,h=0,mi=0,se=0;char mo[16]="";const char*c=s.c_str();const char*q=strchr(c,',');if(q)c=q+1;
  if(sscanf(c,"%d %15s %d %d:%d:%d",&d,mo,&y,&h,&mi,&se)<5){int m=0;if(sscanf(s.c_str(),"%d-%d-%dT%d:%d",&y,&m,&d,&h,&mi)>=5)return mk(y,m,d,h,mi)+TZ;return 0;}
  mo[3]=0;const char*f=strstr(M,low(mo).c_str());if(!f)return 0;int m=(f-M)/3+1;if(y<100)y+=2000;long off=0;size_t p=s.find_last_of(' ');if(p!=str::npos){str z=s.substr(p+1);if(z.size()==5&&(z[0]=='+'||z[0]=='-')){int v=atoi(z.c_str()+1);off=(v/100*3600+v%100*60)*(z[0]=='-'?-1:1);}}
  return days(y,m,d)*86400L+h*3600L+mi*60L+se-off;}
str dmy(time_t t,bool wt){DT a=dt(t),n=dt(time(0));bool today=a.y==n.y&&a.m==n.m&&a.d==n.d;DT ye=dt(time(0)-86400);bool y=a.y==ye.y&&a.m==ye.m&&a.d==ye.d;str r=today?str("сегодня"):y?str("вчера"):fmt("%d %s",a.d,MON[a.m]);if(a.y!=n.y)r+=fmt(" %d",a.y);if(wt&&(a.h||a.mi))r+=fmt(", %d:%02d",a.h,a.mi);return r;}
str ago(time_t t){long s=time(0)-t;if(s<0)return dmy(t);if(s<60)return "только что";if(s<3600)return fmt("%ld мин назад",s/60);if(s<6*3600)return fmt("%ld ч назад",s/3600);return dmy(t);}
bool readf(const str&p,str&o){FILE*f=fopen(p.c_str(),"rb");if(!f)return false;o.clear();char b[65536];size_t n;while((n=fread(b,1,sizeof b,f))>0)o.append(b,n);fclose(f);return true;}
bool writef(const str&p,const str&d,bool sync){str t=p+".tmp";FILE*f=fopen(t.c_str(),"wb");if(!f)return false;bool ok=fwrite(d.data(),1,d.size(),f)==d.size();ok=fflush(f)==0&&ok;if(sync)fsync(fileno(f));ok=fclose(f)==0&&ok;if(!ok){remove(t.c_str());return false;}return rename(t.c_str(),p.c_str())==0;}
str inflateBuf(const unsigned char*p,size_t n,size_t raw){str r(raw,0);uLongf l=raw;if(uncompress((Bytef*)&r[0],&l,p,n)!=Z_OK)return "";r.resize(l);return r;}
str sha256(const str&d){static const uint32_t K[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  uint32_t H[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};str m=d;m+=char(0x80);while(m.size()%64!=56)m+=char(0);uint64_t L=(uint64_t)d.size()*8;for(int i=7;i>=0;i--)m+=char(L>>(i*8));
  auto R=[](uint32_t x,int n){return x>>n|x<<(32-n);};for(size_t o=0;o<m.size();o+=64){uint32_t w[64];const unsigned char*q=(const unsigned char*)m.data()+o;for(int i=0;i<16;i++)w[i]=(uint32_t)q[i*4]<<24|q[i*4+1]<<16|q[i*4+2]<<8|q[i*4+3];for(int i=16;i<64;i++)w[i]=w[i-16]+(R(w[i-15],7)^R(w[i-15],18)^w[i-15]>>3)+w[i-7]+(R(w[i-2],17)^R(w[i-2],19)^w[i-2]>>10);uint32_t v[8];memcpy(v,H,32);for(int i=0;i<64;i++){uint32_t a=v[7]+(R(v[4],6)^R(v[4],11)^R(v[4],25))+((v[4]&v[5])^(~v[4]&v[6]))+K[i]+w[i],b=(R(v[0],2)^R(v[0],13)^R(v[0],22))+((v[0]&v[1])^(v[0]&v[2])^(v[1]&v[2]));v[7]=v[6];v[6]=v[5];v[5]=v[4];v[4]=v[3]+a;v[3]=v[2];v[2]=v[1];v[1]=v[0];v[0]=a+b;}for(int i=0;i<8;i++)H[i]+=v[i];}
  str r;for(auto x:H)r+=fmt("%08x",x);return r;}
// ---- JSON
static const J JN;
const J&J::operator[](const char*k)const{for(auto&x:o)if(x.first==k)return x.second;return JN;}
const J&J::operator[](size_t i)const{return i<a.size()?a[i]:JN;}
struct JP{const char*p,*e;int depth=0;void ws(){while(p<e&&(unsigned char)*p<=32)p++;}
  bool S(str&r){if(p>=e||*p!='"')return false;p++;while(p<e&&*p!='"'){if(*p=='\\'){p++;if(p>=e)return false;switch(*p){case'n':r+='\n';break;case't':r+='\t';break;case'r':break;case'b':case'f':r+=' ';break;case'u':{if(e-p<5)return false;unsigned u=strtoul(str(p+1,4).c_str(),0,16);p+=4;if(u>=0xD800&&u<0xDC00&&e-p>6&&p[1]=='\\'&&p[2]=='u'){unsigned l=strtoul(str(p+3,4).c_str(),0,16);u=0x10000+((u-0xD800)<<10)+(l-0xDC00);p+=6;}putu(r,u);break;}default:r+=*p;}p++;}else r+=*p++;}if(p>=e)return false;p++;return true;}
  bool V(J&j){if(++depth>60)return false;ws();if(p>=e)return false;bool ok=true;char c=*p;
    if(c=='{'){j.t=J::OBJ;p++;ws();if(p<e&&*p=='}'){p++;}else for(;;){ws();str k;if(!S(k)){ok=false;break;}ws();if(p>=e||*p!=':'){ok=false;break;}p++;j.o.emplace_back(k,J());if(!V(j.o.back().second)){ok=false;break;}ws();if(p<e&&*p==','){p++;continue;}if(p<e&&*p=='}'){p++;break;}ok=false;break;}}
    else if(c=='['){j.t=J::ARR;p++;ws();if(p<e&&*p==']'){p++;}else for(;;){j.a.emplace_back();if(!V(j.a.back())){ok=false;break;}ws();if(p<e&&*p==','){p++;continue;}if(p<e&&*p==']'){p++;break;}ok=false;break;}}
    else if(c=='"'){j.t=J::STR;ok=S(j.s);}
    else if(!strncmp(p,"null",min<long>(4,e-p))&&e-p>=4){p+=4;}else if(e-p>=4&&!strncmp(p,"true",4)){j.t=J::BOOL;j.n=1;p+=4;}else if(e-p>=5&&!strncmp(p,"false",5)){j.t=J::BOOL;p+=5;}
    else{str n;while(p<e&&(isdigit((unsigned char)*p)||strchr("+-.eE",*p)))n+=*p++;if(n.empty())ok=false;else{j.t=J::NUM;j.n=strtod(n.c_str(),0);}}
    depth--;return ok;}};
bool parseJ(const str&s,J&o){JP p{s.data(),s.data()+s.size()};o=J();return p.V(o);}
