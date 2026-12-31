#include "chain25.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdint>
namespace {
using I=int32_t;using W=uint16_t;
int span(const W* t,int n){int k=0;while(k<n&&t[k])++k;return k;}
int repeat25(const W*p,const W*w,int n){
 int ct=0;
 for(int i=0;i+n<=16;++i)if(!std::memcmp(p+i,w,sizeof(W)*n))++ct;
 return ct;
}
int echoes(const W*p,const W*w,int n){
 int ct=0;
 for(int i=0;i<n;++i)ct+=int(std::find(p,p+16,w[i])!=p+16);
 return ct;
}
int per(int k,int n){return int((1000000LL*k+n/2)/n);}
bool equal25(const W*a,const W*b){return !std::memcmp(a,b,8);}
constexpr int V=250116;
int prob25(const I*t,const I*x){
 const int n=t[0];
 const I* root=t+2+n;int64_t logit=0;
 for(int i=0;i<n;++i){
  const I* node=root;
  while(node[0]!=-1)node=root+4*node[2+(x[node[0]]>node[1])];
  logit+=node[1];root+=4*t[2+i];
 }
 return int(std::floor(1.e6/(1.+std::exp(std::max(-35.,std::min(35.,-double(logit)/262144.))))+.5));
}
}
static_assert(sizeof(PC25Public)==32&&sizeof(PC25Carry)==76&&sizeof(PC25Link)==256,"ABI");
int pc25_link(const PC25Public*table,int n,const PC25Carry*q,PC25Link*z,int enabled){
 if(!z)return 0;
 *z=PC25Link{};
 if(enabled!=1||!table||!q||n<1||n>131072||q->word<1||q->word>21269||q->age<1||
  !q->left[11]||!q->left[15]||!q->anchor[0]||!q->anchor[1]||!q->confirmed[0][0]||!q->confirmed[1][0])return 0;
 auto lookup=[&](uint32_t id)->const PC25Public*{
  auto at=std::lower_bound(table,table+n,id,[](const PC25Public&a,uint32_t k){return a.key<k;});
  return at==table+n||at->key!=id?nullptr:at;
 };
 const uint32_t base=uint32_t(q->word)<<16;
 auto u=lookup(base),s=lookup(base+q->left[15]);
 if(!u&&!s)return 0;
 auto row=s?s:u;
 const auto l=q->left;
 const W *x=q->confirmed[0],*y=q->confirmed[1],*a=row->pair[0],*b=row->pair[1];
 z->have_public=1;z->same1=int(equal25(x,a));z->same2=int(z->same1&&equal25(y,b));
 z->freq=per(row->both,row->total);std::memcpy(z->proposed,row->pair,16);
 int c=0;
 auto add=[&](int v){if(c<PC25_EDGE)z->description[c]=v;++c;};
 add(q->age);add(q->rank);add(q->before);add(q->prob);add(q->path);
 int width=0;for(int j=0;j<16;++j)width+=int(l[j]!=0);
 add(width);add(repeat25(l,q->anchor,2));add(echoes(l,q->anchor,2));
 add(int(s!=nullptr));add(z->same1);add(z->same2);add(int(equal25(y,b)));
 for(auto p:{u,row}){
  add(p?int(p->total):0);add(p?int(p->first):0);add(p?int(p->both):0);
  add(p?per(p->first,p->total):0);add(p?per(p->both,p->total):0);add(p?per(p->both,p->first):0);
  add(int(p&&equal25(x,p->pair[0])));add(int(p&&equal25(y,p->pair[1])));
 }
 for(auto w:{x,y,a,b}){
  int j=span(w,4);if(!j)return 0;
  add(j);add(echoes(l,w,j));add(repeat25(l,w,j));add(int(l[15]==w[0]));
  add(int(w[0]==q->anchor[0]||w[0]==q->anchor[1]));add(int(w[j-1]==q->anchor[0]||w[j-1]==q->anchor[1]));
 }
 add(int(x[0]==a[0]));add(int(y[0]==b[0]));add(int(equal25(x,b)));add(int(equal25(y,a)));
 return c==PC25_EDGE?1:0;
}
int pc25_encode_chain(const PC25Public*table,int n,const PC25Carry*q,int count,PC25Link*z){
 if(!table||!q||!z||count<1||count>500000)return -1;
 int active=0;
 for(int j=0;j<count;++j)active+=pc25_link(table,n,q+j,z+j,1);
 return active;
}
int pc25_open_chain(PC25Chain*m,const void*words,size_t bytes,const void*trees,size_t len){
 if(!m)return 0;
 *m=PC25Chain{};
 if(!words||!bytes||bytes%32||bytes>131072*32||!trees||len%4||len<12||len>4000000||
   uintptr_t(words)%alignof(PC25Public)||uintptr_t(trees)%alignof(I))return 0;
 const auto tab=static_cast<const PC25Public*>(words);
 const auto tree=static_cast<const I*>(trees);
 if(tree[0]!=V||tree[1]!=int(bytes/32)||tree[2]!=int(len/4))return 0;
 for(int i=0;i<tree[1];++i){
  const auto& a=tab[i];
  if((i&&tab[i-1].key>=a.key)||a.both<4||a.first<a.both||a.first>a.total||a.total>100000000||!a.pair[0][0]||!a.pair[1][0])return 0;
 }
 int j=3;
 for(int h=0;h<4;++h){
  if(j+2>tree[2])return 0;
  m->offset[h]=j;
  const int n=tree[j++],total=tree[j++];
  if(n<1||n>120||total<1||total>10000||j+n+total*4>tree[2])return 0;
  const I*w=tree+j;j+=n;
  int p=0;
  for(int k=0;k<n;++k){
   if(w[k]<1||w[k]>127||p+w[k]>total)return 0;
   for(int c=0;c<w[k];++c){
    const I*r=tree+j;
    if(r[0]!=-1&&(unsigned(r[0])>=PC25_EDGE||r[2]<=c||r[3]<=c||r[2]>=w[k]||r[3]>=w[k]))return 0;
    j+=4;
   }
   p+=w[k];
  }
  if(p!=total)return 0;
 }
 if(j!=tree[2])return 0;
 m->params=tree;m->table=tab;m->size=tree[1];m->version=V;return 1;
}
int pc25_offer_chain(const PC25Chain*m,const PC25Carry*q,PC25Suggestion*out,int enabled){
 if(!out)return 0;
 *out=PC25Suggestion{};
 PC25Link r{};
 if(enabled!=1||!m||m->version!=V||!pc25_link(m->table,m->size,q,&r,enabled))return 0;
 auto v=out->estimated;
 for(int k=0;k<4;++k)v[k]=prob25(m->params+m->offset[k],r.description);
 int first=r.same1?0:2*v[0]-3*v[1];
 out->value=4*first+(r.same2?0:3*(2*v[2]-3*v[3]));
 out->short_only=int(first>0);out->promote=int(out->value>0);
 std::memcpy(out->offer,out->promote?q->confirmed:r.proposed,sizeof(out->offer));
 return 1;
}
int pc25_restore(int mode,int enabled,int aligned,int pos,const char*now,int n,const char*then,int l){
 if(enabled!=1||aligned!=1||n<1||n>28||n!=l||!then||!now||mode<1||mode>2||pos==0||pos<0||pos>3||(mode==1&&pos==3))return 0;
 for(int j=0;j<n;++j)if(now[j]!=then[j]||now[j]<'a'||now[j]>'z')return 0;
 return 1;
}

