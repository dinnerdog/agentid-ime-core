#include "policy25.h"
#include "cues25.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
namespace {
constexpr int F=PC25_FULL,N=30,U=1000000,Prec=262144,Head=20;
constexpr int64_t BAD=-100000001;
constexpr int magic=0x35444941;
using I=int32_t;
using L=int64_t;
static_assert(sizeof(I)==4&&sizeof(PC25Spell)==636&&sizeof(PC25Lesson)==28,"packing");
static_assert(sizeof(Observed25)==5056&&sizeof(PC25Query)==148,"ABI");
bool preflight(const I*a,int remaining,int bound,int &used){
 if(remaining<2)return false;
 const int trees=a[0],size=a[1];
 if(trees<1||trees>1500||size<1||size>100000||2+trees+4*size>remaining)return false;
 int at=0;
 for(int j=0;j<trees;++j){
  const int n=a[2+j];if(n<1||n>127||at+n>size)return false;
  for(int i=0;i<n;++i){
   const I* z=a+2+trees+4*(at+i);
   if(z[0]==-1){if(z[2]||z[3]||z[1]<-40*Prec||z[1]>40*Prec)return false;}
   else if(z[0]<0||z[0]>=bound||z[2]<=i||z[2]>=n||z[3]<=i||z[3]>=n)return false;
  }
  at+=n;
 }
 used=2+trees+4*size;return at==size;
}
double score(const PC25Model& model,int k,const I*r){
 const I* data=model.blob+model.offset[k];
 const int trees=data[0];const I* t=data+2+trees;
 L sum=0;
 for(int j=0;j<trees;++j){
  auto z=t;
  while(z[0]>=0)z=t+4*z[2+int(r[z[0]]>z[1])];
  sum+=z[1];t+=4*data[2+j];
 }
 return static_cast<double>(sum)/Prec;
}
double exponent(double x){return std::exp(std::max(-35.,std::min(35.,x)));}
double sigmoid(double x){return 1./(1.+exponent(-x));}
int million(double x){return int(std::min(1000000.,std::max(0.,std::floor(x*U+.5))));}
int hint(const PC25Menu&m,const I*p,int out){
 if(out!=m.h)return 0;
 int best=0;
 for(int i=1;i<N;++i)if(m.legal[i]&&i!=m.h&&i!=m.board[1]&&i!=m.board[2]){
  if(!best||p[i]>p[best])best=i;
 }
 if(!best)return 0;
 const int u=p[best],v=p[m.board[2]];
 return u>=40000&&u-v>=25000&&2*u>=3*v?best:0;
}
int price(const I*pars,int gamma,const PC25Menu&m,const PC25Result& z,I*bid){
 const L alpha=pars[0],epsilon=pars[1],mu=pars[2];
 const int h=m.h,t=m.t;
 auto value=[&](int j){return (L(z.p[j])*(100LL*U+L(gamma)*z.path[j])+50LL*U)/(100LL*U);};
 int best=h;L hi=0;
 for(int j=0;j<N;++j){
  bid[j]=I(BAD);if(!m.legal[j]||j==h)continue;
  const int u=z.p[j];
  const L wrong=std::max(0,U-z.p[h]-u);
  const L b=value(j)+(h==t?(mu*u+50)/100:0);
  const L c=(alpha*value(h)+epsilon*wrong+50)/100+(j==t?(mu*(U-u)+50)/100:0);
  const L v=(b-c)*100000000LL/(b+c+120000);
  bid[j]=I(v);if(v>hi){hi=v;best=j;}
 }
 return best;
}
constexpr int Ret[]={1,2,3,8,9,14,15,16,17,18,20,24,25,26,27,28,29,33,44,45,46,47,48,49,52,53,55,59,61,64,75,76,77,81,82,83,84,95,96,97,98,99};
static_assert(sizeof(Ret)/sizeof(*Ret)==42,"return contrasts");
int estimate(const PC25Model&m,const PC25Menu&menu,const Observed25&f,
 const I*rows,int count,I*joint,PC25Result& z){
 const I*b=m.blob;
 const I t=z.t=menu.t,h=z.h=menu.h;
 std::copy_n(menu.board,5,z.visible);
 const I*at[N]{};
 double ctx[N]{},alt[N]{};
 double other=0,switchMass=0;
 int offset=0,rival=0;L hi=-1;
 for(int j=0;j<N;++j)if(!j||menu.legal[j]){
  if(offset>=count)return 0;
  auto r=at[j]=rows+offset*F;++offset;
  if(j&&j!=t){
   const L strength=L(r[9])*4+L(r[2])*45000+L(r[84])*6;
   if(strength>hi){hi=strength;rival=j;}
  }
  const double bias=.25*std::log(std::max(150,r[9])/1.e6)+.36*std::log(std::max(150,r[84])/1.e6)-.17*std::min(5,r[3]);
  ctx[j]=exponent(score(m,0,r)+bias);
  if(j!=t){alt[j]=exponent(score(m,1,r)+bias);other+=ctx[j];switchMass+=alt[j];}
  z.path[j]=million(sigmoid(score(m,2,r)));
 }
 if(!rival||!at[t]||!at[h]||count!=offset||other<=0.||switchMass<=0.)return 0;
 std::copy_n(at[t],F,joint);
 for(int c=0;c<42;++c){
  const int col=Ret[c];
  const I a=at[t][col],r=at[rival][col],o=at[h][col];
  joint[F+c]=r;joint[F+42+c]=o;joint[F+84+c]=a-r;joint[F+126+c]=a-o;
 }
 double blended=b[6]*std::log(ctx[t]/other);
 for(int j=0;j<4;++j)if(b[7+j]){
  const double v=score(m,3+j,joint)+((j&1)?std::log(32.):0.);
  blended+=b[7+j]*v;
 }
 blended+=b[11]*(double(f.scale[4])/Prec);
 const double r=sigmoid(blended/20.);
 z.p[t]=million(r);
 for(int j=0;j<N;++j)if(j!=t&&at[j]){
  const double a=((100-b[12])*(ctx[j]/other)+b[12]*(alt[j]/switchMass))/100.;
  z.p[j]=million((1.-r)*a);
 }
 z.head=price(b+14,b[13],menu,z,z.bid);
 z.tip=hint(menu,z.p,z.head);
 z.utility=price(b+17,b[13],menu,z,z.utility_bid);
 z.utility_tip=hint(menu,z.p,z.utility);
 return 1;
}
bool sensible(const PC25Query&q,const Observed25&f){
 if(f.active!=1||f.usable!=1||f.count<2||f.count>24||f.shown<3||f.shown>12||q.teacher<1||q.teacher>f.count||q.age<=0)return false;
 int n=0;for(int j=0;j<16;++j){
  if(!q.left[j]){if(n)return false;continue;}
  if(q.left[j]<0x4e00||q.left[j]>=0xa000)return false;
  ++n;
 }
 if(n<5)return false;
 for(int j=0;j<f.count;++j)if(unsigned(f.context[j])>U||unsigned(f.personal[j])>U||unsigned(f.survival[j])>U)return false;
 for(int k=0;k<std::min(5,f.shown);++k){
  if(!f.menu[k][0]||f.menu[k][32])return false;
  for(int j=0;j<69;++j)if(f.scores[k][j]<-400000000||f.scores[k][j]>400000000)return false;
 }
 // Exclude diagnostics 63 and 64. V24 uses -1000000000 for a missing display bid.
 for(int j=0;j<63;++j)if(f.scale[j]<-500000000||f.scale[j]>500000000)return false;
 return true;
}
}
int pc25_open(PC25Model*out,const void*blob,size_t bytes,const void*vocab,size_t cap,const void*index,size_t length){
 if(!out)return 0;
 *out=PC25Model{};
 const uint16_t v=1;
 if(*reinterpret_cast<const unsigned char*>(&v)!=1||!blob||!vocab||!index||bytes<Head*4u||bytes%4||bytes>16*1024*1024||
  uintptr_t(blob)%alignof(I)||uintptr_t(vocab)%alignof(PC25Spell)||uintptr_t(index)%alignof(PC25Cue))return 0;
 auto a=static_cast<const I*>(blob);
 if(a[0]!=magic||a[1]!=2501||a[2]!=int(bytes/4)||a[3]<3||a[3]>65535||a[4]<1||a[4]>1000000||
    a[5]!=7||cap!=size_t(a[3])*sizeof(PC25Spell)||length!=size_t(a[4])*sizeof(PC25Cue))return 0;
 int sum=0;
 for(int j=6;j<12;++j){if(unsigned(a[j])>20)return 0;sum+=a[j];}
 if(sum!=20||unsigned(a[12])>100||unsigned(a[13])>250)return 0;
 for(int j:{14,17})if(unsigned(a[j])>400||unsigned(a[j+1])>250||unsigned(a[j+2])>48000)return 0;
 PC25Model m{};m.blob=a;m.vocabulary=static_cast<const PC25Spell*>(vocab);m.cues=index;
 m.count=a[4];m.keys=a[3];m.bytes=int(bytes);
 int position=Head;
 for(int j=0;j<7;++j){
  m.offset[j]=position;int step=0;
  if(!preflight(a+position,a[2]-position,j<3?F:420,step))return 0;
  position+=step;
 }
 if(position!=a[2])return 0;
 const auto ptr=static_cast<const PC25Cue*>(index);
 for(int j=0;j<m.count;++j)if(!ptr[j].key||(j&&ptr[j-1].key>=ptr[j].key)||ptr[j].pos>52||ptr[j].neg>52)return 0;
 for(int j=1;j<m.keys;++j){
  const auto& s=m.vocabulary[j];
  if(s.n<2||s.n>52||s.official<2||s.official>24||s.official>s.n||s.letters<=0||s.letters>16)return 0;
 }
 m.logo=magic;*out=m;return 1;
}
int pc25_apply(const PC25Model*model,const PC25Lesson*past,const PC25Query*q,const int16_t*last5,const Observed25*f,
 PC25Workspace*w,PC25Result*out,int enabled){
 if(!out)return 0;
 *out=PC25Result{};
 if(enabled!=1||!model||model->logo!=magic||!past||!q||!last5||!f||!w||q->key<=0||q->key>=model->keys||
    q->key!=past->code||q->teacher!=past->trace.teacher||!sensible(*q,*f))return 0;
 const auto s=model->vocabulary+q->key;
 PC25Menu menu{};
 int n=pc25_describe(s,q,f,&menu,w->rows0,N,1),rc=0;
 if(n>0&&pc25_extend(s,q,&menu,&past->trace,last5,w->rows0,w->rows1,n,1)==n&&
    pc25_cue(static_cast<const PC25Cue*>(model->cues),model->count,q,&menu,w->rows1,w->rows2,n,1)==n)
  rc=estimate(*model,menu,*f,w->rows2,n,w->choice,*out);
 if(!rc)*out=PC25Result{};
 // Clear the entire caller-owned workspace, including previous longer menus.
 volatile unsigned char* p=reinterpret_cast<volatile unsigned char*>(w);
 for(size_t i=0;i<sizeof(*w);++i)p[i]=0;
 return rc;
}

