#include "network25.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <onnxruntime_cxx_api.h>
namespace {
struct Surface {
 const uint16_t*alphabet;
 Ort::Env env;
 Ort::SessionOptions options;
 Ort::Session session{nullptr};
 Ort::MemoryInfo ram;
 Ort::RunOptions run;
 Surface(const void*ptr,size_t n,const uint16_t*book):
   alphabet(book),env(ORT_LOGGING_LEVEL_FATAL,"local25"),
   ram(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator,OrtMemTypeDefault)){
   env.DisableTelemetryEvents();
   options.DisableCpuMemArena().DisableMemPattern();
  options.AddConfigEntry("session.disable_prepacking","1");
  options.SetIntraOpNumThreads(1);
   options.SetInterOpNumThreads(1);
   options.AddConfigEntry("session.intra_op.allow_spinning","0");
   options.AddConfigEntry("session.inter_op.allow_spinning","0");
   session=Ort::Session(env,ptr,n,options);
   if(session.GetInputCount()!=2||session.GetOutputCount()!=1)throw 1;
 }
};
struct Local25 {
 int32_t x[16]{},key[1]{};float y[52]{};
 ~Local25(){volatile unsigned char*p=reinterpret_cast<volatile unsigned char*>(this);
  for(size_t i=0;i<sizeof(*this);++i)p[i]=0;}
};
}
void* pc25_net_load(const void*ptr,size_t bytes,const uint16_t*alphabet,size_t n)try{
 if(!ptr||bytes<1024||!alphabet||n!=65536)return nullptr;
 return new Surface(ptr,bytes,alphabet);
}catch(...){return nullptr;}
void pc25_net_close(void*h){delete static_cast<Surface*>(h);}
int pc25_net_view(void*h,const uint16_t*c,int n,int k,int16_t*out,int enabled)try{
 if(!out)return 0;
 std::fill_n(out,52,int16_t(0));
 if(!h||!c||n<5||n>16||k<1||k>=7971||enabled!=1)return 0;
 Surface&s=*static_cast<Surface*>(h);Local25 tmp;
 tmp.key[0]=k;
 for(int i=0;i<n;++i){
  auto a=c[n-1-i];
  if(a<0x4E00||a>=0xA000||s.alphabet[a]>=8192)return 0;
  tmp.x[i]=s.alphabet[a];
 }
 constexpr int64_t dims0[2]={1,16},dims1[1]={1},dims2[2]={1,52};
 const char* arg[2]={"context","code"};const char* output[1]={"estimate"};
 std::array<Ort::Value,2> inputs={
  Ort::Value::CreateTensor<int32_t>(s.ram,tmp.x,16,dims0,2),
  Ort::Value::CreateTensor<int32_t>(s.ram,tmp.key,1,dims1,1)};
 auto pred=Ort::Value::CreateTensor<float>(s.ram,tmp.y,52,dims2,2);
 s.session.Run(s.run,arg,inputs.data(),2,output,&pred,1);
 for(float a:tmp.y)if(!std::isfinite(a))return 0;
 for(int i=0;i<52;++i)out[i]=int16_t(std::nearbyint(std::max(-48.f,std::min(48.f,tmp.y[i]))*512.f));
 return 1;
}catch(...){return 0;}
