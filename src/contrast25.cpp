#include "contrast25.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cstddef>
namespace {
int oct(int diff){
 return std::max(-127,std::min(127,diff<0?-((32-diff)/64):((32+diff)/64)));
}
int best_except(const int* v,int n,int t){
 int k=0;for(int i=1;i<=n;++i)if(i!=t&&(!k||v[i]>v[k]))k=i;
 return k;
}
}
int pc25_record(PC25Trace*r,const int16_t* p,int t,int n,int enabled){
 if(!r)return 0;
 *r=PC25Trace{};
 if(enabled!=1||!p||n<2||n>24||t<1||t>n)return 0;
 for(int j=0;j<n;++j)r->old[j]=int8_t(oct(int(p[j])-p[t-1]));
 r->count=uint8_t(n);r->teacher=uint8_t(t);return 1;
}
int pc25_extend(const PC25Spell*s,const PC25Query*q,const PC25Menu*m,
 const PC25Trace*r,const int16_t* trim,const int32_t* base,int32_t* out,int cap,int enabled){
 if(enabled!=1||!s||!q||!m||!r||!trim||!base||!out||cap<1||s->official<2||s->official>24||
    s->n<s->official||s->n>52||m->h<1||m->h>=30||!m->legal[m->h]||m->t<1||m->t>s->official||
    m->t!=r->teacher||r->count!=s->official||m->t!=q->teacher||r->old[m->t-1]!=0)return 0;
 const int t=m->t,n=s->official;
 int full[31]{},small[31]{},old[31]{},rank[31]{},dif[31]{};
 int pos=0,neg=0,avg=0,trans=0,prev=0,past=0,shortRank=0,disagreement=0,iw=0,nh=0;
 int last=0;for(int i=0;i<16;++i)last+=q->left[i]!=0;
 if(last<5)return 0;
 int16_t mx=*std::max_element(trim,trim+s->n);
 int16_t big=*std::max_element(q->logits,q->logits+s->n);
 for(int j=1;j<=n;++j){
  if(!m->legal[j]||m->word[j]!=j||r->old[j-1]==-128)return 0;
  full[j]=oct(int(q->logits[j-1])-q->logits[t-1]);
  small[j]=oct(int(trim[j-1])-trim[t-1]);
  old[j]=r->old[j-1];dif[j]=full[j]-old[j];
  pos=std::max(pos,dif[j]);neg=std::min(neg,dif[j]);avg+=std::abs(dif[j]);
  trans+=(full[j]>0)!=(old[j]>0);past+=old[j]>0;prev+=full[j]>0;shortRank+=small[j]>0;
  disagreement+=std::abs(full[j]-small[j]);
  if(j!=t){if(old[j]>-8)++iw;if(full[j]>-8)++nh;}
 }
 int a=best_except(full,n,t),b=best_except(small,n,t),d=best_except(old,n,t);
 int row=0;
 for(int j=0;j<30;++j)if(j==0||m->legal[j]){
  if(row>=cap)return 0;
  int ix=m->word[j];if(ix<0||ix>s->n)return 0;
  int32_t* z=out+row*PC25_RICH;
  std::copy_n(base+row*PC25_FEATURES,PC25_FEATURES,z);
  int c=PC25_FEATURES;auto add=[&](int v){if(c<PC25_RICH)z[c]=v;++c;};
  bool has=ix>0,family=(j>=1&&j<=n);
  int margin=has?int(trim[ix-1])-mx:-65536;
  int wider=has?int(q->logits[ix-1])-big:-65536;
  if(has)for(int k=0;k<s->n;++k)rank[j]+=trim[k]>trim[ix-1];
  // 160..171 are independent of the lesson.
  add(margin);add(rank[j]);add(has&&margin==0);add(wider-margin);
  add(std::abs(wider-margin));add(mx);add(big);add(int(big)-mx);
  add(has?trim[ix-1]:-32768);add(has?q->logits[ix-1]:-32768);
  add(has?int(q->logits[ix-1])-trim[ix-1]:0);add(last==5);
  // 172..179 depend on the confirmed identity, not the earlier margin profile.
  add(full[a]);add(small[a]);add(small[b]);add(full[a]-small[a]);
  add(shortRank);add(a==b);add(disagreement);add(family?full[j]-small[j]:0);
  // 180..207 use the historical profile.
  add(old[a]);add(old[d]);add(old[b]);add(d==a);add(d==b);add(d==j);
  add(full[d]);add(full[d]-old[d]);add(dif[a]);add(dif[b]);add(pos);add(neg);
  add(avg);add(avg/n);add(trans);add(past);add(prev-past);add(shortRank-past);
  add(iw);add(nh-iw);add(family?old[j]:-128);add(family?dif[j]:-256);
  add(family?std::abs(dif[j]):0);add(family?int(full[j]>0)-int(old[j]>0):0);
  add(family?old[j]-old[d]:-256);add(family?dif[j]-dif[a]:-512);
  add(family?std::min(old[j],full[j]):-128);add(family?std::max(old[j],full[j]):-128);
  if(c!=PC25_RICH)return 0;
  ++row;
 }
 return row;
}
int pc25_rich(int count,const PC25Spell*bank,int nbank,const PC25Query*q,const PC25Menu*m,
 const int16_t* old,const int16_t* narrow,const int32_t* base,int32_t* out,int capacity){
 if(!bank||!q||!m||!old||!narrow||!base||!out||count<0||count>400000||nbank<=1||capacity<1)return -1;
 int r=0;
 for(int i=0;i<count;++i){
  if(q[i].key<1||q[i].key>=nbank)return -1-i;
  const auto& s=bank[q[i].key];PC25Trace trace{};
  if(!pc25_record(&trace,old+i*52,q[i].teacher,s.official,1))return -1-i;
  int rows=pc25_extend(&s,q+i,m+i,&trace,narrow+i*52,base+size_t(r)*PC25_FEATURES,out+size_t(r)*PC25_RICH,capacity-r,1);
  if(rows<=0)return -1-i;
  r+=rows;
 }
 return r;
}
