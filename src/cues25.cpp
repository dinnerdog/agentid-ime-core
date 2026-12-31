#include "cues25.h"
#include <algorithm>
int pc25_cue(const PC25Cue* index,int size,const PC25Query* q,const PC25Menu*m,
 const int32_t* original,int32_t* out,int capacity,int enabled){
 if(!index||size<1||!q||!m||!original||!out||capacity<1||enabled!=1||m->t<1||m->t>24||
    m->h<1||m->h>=30||q->teacher!=m->t||q->key<1||q->key>=65536)return 0;
 PC25Cue a[3]{};
 for(int j=0;j<3;++j){
  uint64_t key=pc25_suffix(q->key,q->left,j+1);
  const auto* at=std::lower_bound(index,index+size,key,[](const PC25Cue& x,uint64_t b){return x.key<b;});
  if(at!=index+size&&at->key==key)a[j]=*at;
 }
 int r=0;
 for(int b=0;b<30;++b)if(!b||m->legal[b]){
  if(r>=capacity)return 0;
  int32_t* z=out+r*PC25_WIDTH;
  std::copy_n(original+r*PC25_RICH,PC25_RICH,z);
  int c=PC25_RICH,l=0,low=0,high=0,bonus=0,down=0,previous=0;
  int choice=m->word[b],home=m->word[m->h],teacher=m->t;
  for(int j=0;j<3;++j){
   auto v=a[j];
   auto score=[&](int slot){return !slot?0:slot==v.pos?int(v.bonus):slot==v.neg?int(v.penalty):0;};
   int vj=score(choice);
   z[c++]=v.count;z[c++]=v.weight;z[c++]=v.bonus;z[c++]=v.penalty;
   z[c++]=vj;z[c++]=score(home);z[c++]=vj-score(home);
   z[c++]=choice>0&&choice==v.pos;z[c++]=choice>0&&choice==v.neg;
   if(v.key)l=j+1;
   low=std::min(low,vj);high=std::max(high,vj);
   bonus+=vj;down+=score(home);previous+=score(teacher);
  }
  z[c++]=l;z[c++]=low;z[c++]=high;z[c++]=bonus;z[c++]=down;
  // 240 onward use a past confirmation.
  for(int j=0;j<3;++j){
   auto v=a[j];int t=teacher==v.pos?v.bonus:teacher==v.neg?v.penalty:0;
   z[c++]=t;z[c++]=z[PC25_RICH+j*9+4]-t;z[c++]=t>0;
  }
  z[c++]=previous;z[c++]=bonus-previous;z[c++]=down-previous;
  if(c!=PC25_WIDTH)return 0;
  ++r;
 }
 return r;
}
int pc25_join(int n,const PC25Cue* index,int size,const PC25Query* q,const PC25Menu*m,
    const int32_t* original,int32_t* out,int capacity){
 if(n<=0||n>400000||!q||!m||!original||!out||capacity<=0)return -1;
 int r=0;
 for(int j=0;j<n;++j){
  int step=pc25_cue(index,size,q+j,m+j,original+size_t(r)*PC25_RICH,out+size_t(r)*PC25_WIDTH,capacity-r,1);
  if(step<=0)return -1-j;
  r+=step;
 }
 return r;
}
