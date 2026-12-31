// One confirmed lesson per active editor. No text storage, logging, or auto-commit.
#include "aid25.h"
#include "src/desktop25.h"
#include <filesystem>
#include <algorithm>
#include <cstring>
#include <memory>
#include <cstdint>
#include <new>
namespace {
constexpr int threshold=900000; // model mass, in millionths, not measured accuracy
template<class T> void wipe(T& target){
    volatile unsigned char* p=reinterpret_cast<volatile unsigned char*>(&target);
    for(size_t i=0;i<sizeof(target);++i)p[i]=0;
}
struct Scratch {
    char16_t pin[16]{},left[17]{},word[3]{};
    Win25Observation result{};
    ~Scratch(){wipe(*this);}
};
bool readPin(const char* in,char16_t* key) {
    if(!in)return false;
    int n=0;
    while(in[n]){
        if(n==15 || in[n]<'a'||in[n]>'z')return false;
        key[n]=char16_t(in[n]);++n;
    }
    return n>=2;
}
bool han(uint16_t c){return c>=0x4e00 && c<=0x9fff;}
bool readHan(const char* text,char16_t* out,int lo,int hi) {
    auto p=reinterpret_cast<const unsigned char*>(text);
    if(!p)return false;
    int n=0;
    while(*p){
        if(n>=hi || p[0]<0xe4 || p[0]>0xe9 ||
           (p[1]&192)!=128 || (p[2]&192)!=128)return false;
        uint16_t c=uint16_t(((p[0]&15)<<12)|((p[1]&63)<<6)|(p[2]&63));
        if(!han(c))return false;
        out[n++]=char16_t(c);
        p+=3;
    }
    return n>=lo;
}
struct Session {
    std::unique_ptr<void,decltype(&mobile25_close)> engine{nullptr,mobile25_close};
    char16_t key[16]{};
    int age=0;
    enum {None, Selection, Advance} undo=None;
    void reset(){
        if(engine && mobile25_undo(engine.get())<0)engine.reset();
        age=0;undo=None;wipe(key);
    }
    ~Session(){reset();}
};
struct Asset {const char* name; uintmax_t length;};
constexpr Asset assets[]={
#if defined(__APPLE__) || defined(AID25_DIRECT)
#include "sizes-ios.inc"
#else
#include "sizes.inc"
#endif
};
}
void* aid25_open(const char* root)try{
    namespace fs=std::filesystem;
    if(!root||!*root||mobile25_size()!=sizeof(Win25Observation))return nullptr;
    for(auto& a:assets){
        auto f=fs::u8path(root)/a.name;
        if(!fs::is_regular_file(f)||fs::file_size(f)!=a.length)return nullptr;
    }
    auto s=std::make_unique<Session>();
    s->engine.reset(mobile25_open(root,1));
    return s->engine?s.release():nullptr;
}catch(...){return nullptr;}
void aid25_close(void* p){delete static_cast<Session*>(p);}
void aid25_reset(void* p){if(p)static_cast<Session*>(p)->reset();}
int aid25_tap(void* p,const char* pin,const char* word,const char* left){
    auto s=static_cast<Session*>(p);
    if(!s)return 0;
    s->reset();
    Scratch q;
    if(!s->engine || !readPin(pin,q.pin)||!readHan(word,q.word,2,2)||
       !readHan(left,q.left,5,16)||mobile25_find(s->engine.get(),q.pin,q.word,1)<=0)return 0;
    if(mobile25_teach(s->engine.get(),q.pin,q.word,q.left,1)!=1){s->reset();return 0;}
    std::copy_n(q.pin,16,s->key);
    s->age=1;s->undo=Session::Selection;
    return 1;
}
void aid25_step(void* p){
    auto s=static_cast<Session*>(p);
    if(!s||!s->age)return;
    if(s->age>=100000000){s->reset();return;}
    ++s->age;s->undo=Session::Advance;
}
int aid25_undo(void* p){
    auto s=static_cast<Session*>(p);
    if(!s||s->undo==Session::None)return 0;
    if(s->undo==Session::Selection)s->reset();
    else {--s->age;s->undo=Session::None;}
    return 1;
}
int aid25_hint(void* p,const char* pin,const char* left,char out[16]){
    if(!out)return 0;
    std::memset(out,0,16);
    auto s=static_cast<Session*>(p);
    if(!s || !s->engine || !s->age)return 0;
    Scratch q;
    if(!readPin(pin,q.pin)||!std::equal(q.pin,q.pin+16,s->key)||
       !readHan(left,q.left,5,16))return 0;
    const int rc=mobile25_evaluate(s->engine.get(),q.pin,q.left,s->age,1,&q.result);
    if(rc!=2 || q.result.got!=2 || !q.result.observation.usable)return 0;
    // Never change the host lead. Only an official full-spelling member
    // endorsed by the main policy or the previous explicit confirmation
    // can be suggested. Utility, Reserve, Tail and auto-accept are excluded.
    const auto &r=q.result.result;
    for(int j:{r.tip,r.head,r.t}){
        if(j<=0 || j>24 || r.p[j]<threshold)continue;
        auto w=pc25_word(&q.result.observation,j);
        if(!w||!han(w[0])||!han(w[1])||w[2])continue;
        q.word[0]=char16_t(w[0]);q.word[1]=char16_t(w[1]);
        if(mobile25_find(s->engine.get(),q.pin,q.word,1)<=0)continue;
        for(int i=0;i<2;++i){
            out[3*i]=char(224|(w[i]>>12));
            out[3*i+1]=char(128|((w[i]>>6)&63));
            out[3*i+2]=char(128|(w[i]&63));
        }
        return 1;
    }
    return 0;
}
