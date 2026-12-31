#include "features25.h"
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <cstring>
#include <array>
namespace {
constexpr int K=PC25_BOARD;
constexpr int M=PC25_FEATURES;
constexpr int U=1000000;
int ratio(int64_t a,int64_t b){return b>0?int((a*U+b/2)/b):0;}
int evidence(int a,int b){return ratio(int64_t(a)+1,int64_t(a)+b+2);}
int first(const int* v,const int* ok,int omit=-1){
 int best=-1;
 for(int j=1;j<K;++j)if(ok[j]&&j!=omit&&(best<0||v[j]>v[best]))best=j;
 return best;
}
int highest(const int* v,const int* ok,int other){int x=first(v,ok,other);return x>0?v[x]:0;}
bool pair_eq(const uint16_t* a,const uint16_t* b){return a[0]&&a[1]&&a[0]==b[0]&&a[1]==b[1];}
int inspect(const PC25Spell& s,const PC25Query& q,const Observed25& f,PC25Menu& z,int32_t* rows,int cap){
 if(!f.usable||f.count<2||f.count>24||s.official!=f.count||s.n<s.official||s.n>52||s.letters<1||s.letters>16||
    q.teacher<1||q.teacher>f.count||q.age<=0||q.age>100000000||f.shown<3||f.shown>12)return 0;
 const int n=s.official,t=q.teacher;z.t=t;
 int count=1;
 for(int i=0;i<K;++i)z.rank[i]=12;
 for(int i=0;i<n;++i){
  if(!pair_eq(f.member[i],s.word[i])||f.member[i][2]!=0||f.rank[i]<0||f.rank[i]>12)return 0;
  z.legal[i+1]=1;++count;
  z.rank[i+1]=f.rank[i];z.word[i+1]=i+1;z.context[i+1]=f.context[i];
 }
 for(int r=0;r<std::min(5,f.shown);++r){
  const auto* w=f.menu[r];if(!w[0])return 0;
  int at=0;
  if(w[1]&&!w[2])for(int j=0;j<s.n;++j)if(pair_eq(s.word[j],w)){at=j+1;break;}
  if(at>0&&at<=n){
   if(z.rank[at]!=r)return 0;
   z.board[r]=at;
  }else{
   z.board[r]=25+r;z.legal[25+r]=1;z.rank[25+r]=r;z.word[25+r]=at;++count;
  }
 }
 if(count>cap)return 0;
 const int h=z.h=z.board[0];
 int length=0;for(int j=0;j<16;++j)length+=q.left[j]!=0;
 if(length<5)return 0;

 int best=-32768;
 for(int i=0;i<s.n;++i){
  if(s.support[i]<0||s.support[i]>1000000000||s.freq[i]<0||s.freq[i]>1000000000)return 0;
  best=std::max(best,int(q.logits[i]));
 }
 int64_t norm=0,pop=0;
 int expv[52]{};
 for(int j=0;j<s.n;++j){
  expv[j]=int(std::floor(1e8*std::exp((double(q.logits[j])-best)/512.)+.5));
  norm+=expv[j];pop+=int64_t(s.support[j]);
 }
 if(norm<=0||pop>2000000000)return 0;
 int nr[K]{},tail[K]{},fr[K]{},amount[K]{},prior[K]{},logit[K]{},teacher[K]{},past[K]{};
 int64_t rest=norm,remain=pop;
 int qfam=0;
 for(int j=1;j<K;++j)if(z.legal[j]){
  const int a=z.word[j]-1;
  logit[j]=-65536;
  if(a>=0){
   z.lexical[j]=ratio(expv[a],norm);
   amount[j]=s.support[a];fr[j]=s.freq[a];prior[j]=ratio(2LL*s.support[a]+1,2LL*pop+s.n);
   logit[j]=int(q.logits[a])-best;
   rest-=expv[a];remain-=amount[j];
  }
  if(j<=n){
   teacher[j]=f.personal[j-1];past[j]=f.survival[j-1];tail[j]=f.scale[38+j];
   qfam+=z.lexical[j];
  } else if(j==h)tail[j]=f.scale[38];
 }
 if(rest<0||remain<0)return 0;
 z.lexical[0]=ratio(rest,norm);amount[0]=int(remain);prior[0]=ratio(remain,pop);
 int x=first(z.context,z.legal),l=first(z.lexical,z.legal),p=first(prior,z.legal),o=first(z.lexical,z.legal,t);
 if(x<0||l<0||p<0||o<0)return 0;
 const int cx=highest(z.context,z.legal,x),cl=highest(z.lexical,z.legal,l);
 for(int j=0;j<K;++j)if(z.legal[j])for(int k=1;k<K;++k)if(z.legal[k])nr[j]+=(z.lexical[k]>z.lexical[j]);
 int r=0;
 for(int j=0;j<K;++j)if(j==0||z.legal[j]){
  int32_t* a=rows+M*r++;int col=0;
  auto put=[&](int v){if(col<M)a[col]=v;++col;};
  bool family=j>0&&j<=n;
  int k=z.rank[j];bool shown=k<5;
  const uint16_t* w=family?s.word[j-1]:(shown?f.menu[k]:nullptr);
  int exact=0,firstChar=0,lastChar=0,distance=17;
  if(w&&w[0])for(int b=0;b<16;++b)if(q.left[b]){
   firstChar+=q.left[b]==w[0];lastChar+=q.left[b]==w[1];
   if(b<15&&pair_eq(q.left+b,w)){++exact;distance=15-b;}
  }
  // Columns 0..71 have no learned-word or new-network input.
  put(j==0);put(j>24);put(j==h);put(k);put(f.shown);put(s.letters);put(length);put(n);
  put(j==x);put(z.context[j]);put(z.context[x]);put(cx);put(z.context[h]);put(z.context[x]-cx);
  put(evidence(z.context[j],z.context[h]));put(evidence(z.context[j],j==x?cx:z.context[x]));
  put(exact);put(firstChar);put(lastChar);put(distance);put(past[j]);put(past[h]);
  put(f.cue[0]);put(f.cue[1]);
  for(int i=0;i<4;++i)put(f.lift[i][family?j:0]);
  const int* b=shown?f.scores[k]:nullptr;
  for(int d:{0,1,2,3,4,5,6,7,8,9,12,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,40,42,51,60,66})put(b?b[d]:-12000000);
  for(int d:{0,17,18,20,21,27})put(b?b[d]-f.scores[0][d]:-12000000);
  put(f.scores[0][0]);put(f.scores[1][0]);put(f.scores[0][0]-f.scores[1][0]);put(f.scores[0][17]);put(f.scores[0][27]);
  if(col!=PC25_NODEP)return 0;
  // The entire new support is normalized, but only family and first five are legal.
  put(s.n);put(s.n-n);put(int(pop));put(amount[j]);put(prior[j]);put(fr[j]);put(j==p);put(prior[h]);
  put(z.word[j]>0);put(logit[j]);put(j==l);put(nr[j]);put(z.lexical[j]);put(z.lexical[l]);put(z.lexical[h]);
  put(z.lexical[0]);put(cl);put(qfam);put(z.lexical[x]);put(z.context[l]);
  put(l==x);put(l==h);put(z.lexical[l]-cl);put(evidence(z.lexical[j],j==l?cl:z.lexical[l]));
  put(evidence(z.lexical[j],z.lexical[h]));put(evidence(z.lexical[j],prior[j]));
  put(evidence(z.lexical[j],z.context[j]));put(evidence(z.context[j],prior[j]));
  if(col!=PC25_NOM)return 0;
  // Lesson-based contrasts. Neither the article nor the source is passed in.
  put(j==t);put(h==t);put(x==t);put(q.age);put(f.position[0]);put(f.position[1]);put(f.position[2]);
  put(teacher[j]);put(teacher[t]);put(teacher[h]);put(z.context[t]);put(evidence(z.context[j],z.context[t]));
  put(j>0&&j<=n?f.scale[11+j]:(j==h?f.scale[11]:(j==z.board[2]?f.scale[36]:f.scale[37])));
  put(f.scale[4]);put(f.scale[5]);put(f.scale[6]==j&&j!=0);put(f.scale[7]==j&&j!=0);
  for(int u=0;u<4;++u)put(f.scale[u]);
  for(int u=0;u<5;++u)put(f.before[u]);
  put(past[t]);put(tail[j]);put(tail[t]);put(tail[h]);
  for(int u=0;u<4;++u)put(f.lift[u][t]);
  // Coupling of observed lesson, host and current lexical evidence.
  put(l==t);put(o==j);put(o==h);put(p==t);put(nr[t]);put(logit[t]);put(prior[t]);put(prior[o]);
  put(amount[t]);put(z.lexical[t]);put(z.lexical[o]);put(evidence(z.lexical[j],z.lexical[t]));
  put(evidence(z.lexical[t],z.context[t]));put(evidence(z.lexical[t],prior[t]));
  put(evidence(z.lexical[t],1000000-z.lexical[t]));put(evidence(z.lexical[j],1000000-z.lexical[t]));
  put(evidence(z.lexical[j],z.lexical[o]));put(evidence(z.lexical[o],z.context[o]));
  put(z.context[o]);put(teacher[o]);put(z.rank[o]);put(z.rank[l]);put(tail[o]);put(z.lexical[t]-z.lexical[o]);
  put(z.lexical[j]-z.lexical[t]);put(evidence(z.context[o],z.context[t]));
  if(col!=M)return 0;
 }
 return r;
}
}
int pc25_describe(const PC25Spell*s,const PC25Query*q,const Observed25*f,PC25Menu*m,int32_t*rows,int capacity,int enabled){
 if(!m)return 0;
 *m=PC25Menu{};
 if(enabled!=1||!s||!q||!f||!rows||capacity<1)return 0;
 return inspect(*s,*q,*f,*m,rows,capacity);
}
int pc25_many(int n,const PC25Spell* bank,int size,const PC25Query*q,const Observed25*f,PC25Menu* menu,int32_t*rows,int capacity){
 if(!bank||!q||!f||!menu||!rows||n<0)return -1;
 int r=0;
 for(int i=0;i<n;++i){
  if(q[i].key<1||q[i].key>=size)return -1-i;
  int count=pc25_describe(bank+q[i].key,q+i,f+i,menu+i,rows+r*M,capacity-r,1);
  if(count<=0)return -1-i;
  r+=count;
 }
 return r;
}
