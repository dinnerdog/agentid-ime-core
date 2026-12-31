#include "desktop25.h"
#include "mapped25.hpp"
#include "network25.h"
#include "cues25.h"
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <vector>
#include <cstring>
#include <memory>
#include <string>
#include <chrono>
#include <array>
#include <cwchar>
extern "C" {
void* aim_start(const char*,const char*,const char*);
int aim_undo(void*);
int aim_teach(void*,const char16_t*,const char16_t*,const char16_t*,int);
int aim_eval(void*,const char16_t*,const char16_t*,uint32_t,int,Observed25*);
int aim_size(void);
void aim_close(void*);
}
namespace {
using P=std::filesystem::path;
using Clock=std::chrono::steady_clock;
using Codes=std::array<char,16>;
template<class T>
std::vector<T> read_asset(const P&path){
 std::ifstream f(path,std::ios::binary|std::ios::ate);
 if(!f)throw 1;
 auto n=static_cast<int64_t>(f.tellg());
 if(n<=0||n>1024LL*1024*180||n%sizeof(T)!=0)throw 1;
 std::vector<T> v(size_t(n)/sizeof(T));
 f.seekg(0);if(!f.read(reinterpret_cast<char*>(v.data()),n))throw 1;
 return v;
}
template<class T>void clear25(T&v){
 volatile unsigned char*p=reinterpret_cast<volatile unsigned char*>(&v);
 for(size_t i=0;i<sizeof(T);++i)p[i]=0;
}
struct Trial {
 std::unique_ptr<void,decltype(&aim_close)> host{nullptr,&aim_close};
 Mapped25<int32_t> rules;
 Mapped25<PC25Spell> spells;
 Mapped25<PC25Cue> cues;
 Mapped25<uint16_t> alphabet;
 Mapped25<Codes> codes;
 Mapped25<uint8_t> surface;
 std::unique_ptr<void,decltype(&pc25_net_close)> net{nullptr,&pc25_net_close};
 PC25Model model{};
 PC25Workspace workspace{};
 PC25Session lesson{};
 explicit Trial(const P&dir,bool full){
  if(aim_size()!=sizeof(Observed25))throw 1;
  host.reset(aim_start((dir/"host").u8string().c_str(),(dir/"host"/"index.bin").u8string().c_str(),(dir/"host"/"lookup.bin").u8string().c_str()));
  if(!host)throw 2;
  auto p=dir/"model";
  codes.open(p/"codes.bin");
  spells.open(p/"population.bin");
  if(codes.size()!=7971||codes.size()!=spells.size()||!std::is_sorted(codes.begin(),codes.end()))throw 3;
  if(!full)return;
  rules.open(p/"rules.bin");
  cues.open(p/"suffix.bin");
  if(!pc25_open(&model,rules.data(),rules.size()*4,spells.data(),spells.size()*sizeof(PC25Spell),cues.data(),cues.size()*sizeof(PC25Cue)))throw 4;
  alphabet.open(p/"alphabet.bin");
  surface.open(p/"contrast.onnx");
  net.reset(pc25_net_load(surface.data(),surface.size(),alphabet.data(),alphabet.size()));
  if(!net)throw 5;
 }
 ~Trial(){
  clear25(workspace);pc25_reset(&lesson);
  if(host)aim_undo(host.get());
 }
 int key(const char16_t*p)const{
  if(!p)return 0;
  Codes v{};
  for(int i=0;p[i]!=0;++i){
   if(i>=15||p[i]<L'a'||p[i]>L'z')return 0;
   v[i]=char(p[i]);
  }
  auto it=std::lower_bound(codes.begin(),codes.end(),v);
  return it==codes.end()||*it!=v?0:int(it-codes.begin());
 }
 int which(int k,const char16_t*w)const{
  if(k<=0||k>=int(codes.size())||!w||!w[0]||!w[1]||w[2])return 0;
  auto &s=spells[k];if(s.official<2||s.official>24)return 0;
  for(int j=0;j<s.official;++j)if(w[0]==s.word[j][0]&&w[1]==s.word[j][1])return j+1;
  return 0;
 }
 int reset(){
  int had=lesson.current.code!=0;
  pc25_reset(&lesson);
  if(had&&aim_undo(host.get())!=1)return -1;
  return had;
 }
};
int left25(const char16_t*p,uint16_t*target){
 if(!p)return 0;
 int n=0;
 while(p[n]){
  if(n>=16||p[n]<0x4e00||p[n]>=0xa000)return 0;
  ++n;
 }
 if(n<5)return 0;
 std::copy_n(p,n,target+16-n);return n;
}
struct Teaching25 {
 int16_t z[52]{};
 uint16_t c[16]{};
 ~Teaching25(){clear25(*this);}
};
}
void*mobile25_open(const char*root,int full)try{
 if(!root||!root[0]||(full!=0&&full!=1))return nullptr;
 return new Trial(std::filesystem::u8path(root),full==1);
}catch(...){return nullptr;}
void mobile25_close(void*p){delete static_cast<Trial*>(p);}
int mobile25_size(){return sizeof(Win25Observation);}
int mobile25_undo(void*p){return p?static_cast<Trial*>(p)->reset():0;}
int mobile25_find(void*p,const char16_t*k,const char16_t*w,int enabled){
 if(!p||enabled!=1)return 0;
 auto&d=*static_cast<Trial*>(p);int code=d.key(k);return d.which(code,w);
}
int mobile25_teach(void*p,const char16_t*k,const char16_t*w,const char16_t*c,int enabled)try{
 if(enabled!=1||!p)return 0;
 auto&d=*static_cast<Trial*>(p);
 int code=d.key(k),slot=d.which(code,w);
 Teaching25 t;int len=left25(c,t.c);
 if(!code||!slot||!len)return 0;
 if(d.net&&!pc25_net_view(d.net.get(),t.c+16-len,len,code,t.z,1))return -1;
 if(d.reset()<0)return -2;
 if(aim_teach(d.host.get(),k,w,c,1)!=1)return -3;
 if(d.net){
  if(!pc25_teach(&d.lesson,&d.model,code,slot,t.z,1)){aim_undo(d.host.get());return -4;}
 }else{
  d.lesson.current.code=uint16_t(code);d.lesson.current.trace.teacher=uint8_t(slot);
 }
 return 1;
}catch(...){return -5;}
int mobile25_evaluate(void*p,const char16_t*k,const char16_t*c,int age,int enabled,Win25Observation*out)try{
 if(!out)return 0;
 *out=Win25Observation{};
 if(enabled!=1||!p||age<=0||age>100000000)return 0;
 auto&d=*static_cast<Trial*>(p);
 int code=d.key(k);if(!code)return 0;
 auto&q=out->query;int n=left25(c,q.left);if(!n)return 0;
 auto last=Clock::now();
 auto lap=[&](int i){auto t=Clock::now();out->nanos[i]=std::chrono::duration_cast<std::chrono::nanoseconds>(t-last).count();last=t;};
 const int rc=aim_eval(d.host.get(),k,c,uint32_t(age),1,&out->observation);lap(0);
 if(rc<0||!out->observation.shown){*out=Win25Observation{};return -1;}
 out->got=1;
 if(!d.net||rc!=1||!out->observation.usable||code!=d.lesson.current.code)return 1;
 q.key=code;q.teacher=d.lesson.current.trace.teacher;q.age=age;
 if(!pc25_net_view(d.net.get(),q.left+16-n,n,code,q.logits,1))return 1;
 lap(1);
 if(n==5)std::copy_n(q.logits,52,out->narrow);
 else if(!pc25_net_view(d.net.get(),q.left+11,5,code,out->narrow,1))return 1;
 lap(2);
 if(!pc25_apply(&d.model,&d.lesson.current,&q,out->narrow,&out->observation,&d.workspace,&out->result,1))return 1;
 lap(3);out->got=2;return 2;
}catch(...){if(out)*out=Win25Observation{};return -2;}
