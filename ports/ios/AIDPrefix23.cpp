#include "AIDPrefix23.hpp"
#include <algorithm>
#include <stdexcept>
#include <cstring>
namespace aid_prefix23 {
namespace {
constexpr uint32_t common=20993, records=262144, mask=(1u<<28)-1, held=1u<<28, shared=1u<<29;
void need(bool v){ if(!v)throw std::invalid_argument("CDP22 slot table"); }
}
struct Slot::Impl {
    Slice data;
    uint32_t labels,groups,rows,alphabet;
    bool wildcard;
    std::vector<std::string> roman;
    const unsigned char *ptr(size_t i,size_t count)const {
        need(i<=data.size && count<=data.size-i);
        return reinterpret_cast<const unsigned char*>(data.bytes)+i;
    }
    uint32_t num(size_t i)const {uint32_t x;std::memcpy(&x,ptr(i,4),4);return x;}
    uint16_t small(size_t i)const {uint16_t x;std::memcpy(&x,ptr(i,2),2);return x;}
    explicit Impl(Slice b):data(b){
        need(b.bytes && num(0)==0x37504443 && num(4)==b.size);
        labels=num(8);groups=num(12);rows=num(16);alphabet=small(20);
        unsigned count=small(22),any=num(24);
        need(count>1 && count<=512 && alphabet>1 && alphabet<16384 && num(28)==records);
        need((!any||any==8192)&&labels>=32&&labels<=32768&&labels%4==0&&groups==labels+4*alphabet);
        need(rows==groups+4*(common+2)&&b.size==rows+records*4&&num(groups)==0);
        need(num(groups+4*common)==records-any&&num(rows-4)==records);
        wildcard=any>0;
        unsigned pos=32;
        for(unsigned i=0;i<count;i++){
            unsigned n=*ptr(pos++,1);
            need(n<=6 && ((n==0)==(i==0)) && pos+n<=labels);
            roman.emplace_back(reinterpret_cast<const char*>(ptr(pos,n)),n);pos+=n;
        }
        need(pos+3>=labels);
    }
    const std::string& voice(unsigned i)const{need(i<alphabet);return roman.at(small(labels+4*i+2));}
    char16_t surface(unsigned i)const{need(i<alphabet);return small(labels+4*i);}
    std::string spell(unsigned y)const{return voice((y&mask)>>14)+voice(y&16383);}
    unsigned start(unsigned h,const std::string& key,int n)const{
        if(n<=0)return 0;
        auto lo=num(groups+4*h),hi=num(groups+4*h+4);
        need(hi<=records && lo<=hi);
        while(lo<hi){
            unsigned mid=(lo+hi)/2,v=num(rows+4*mid),y=v&mask;
            int k=int(v>>28),l=std::min(k,n);
            auto& a=voice(y>>14);
            int split=int(a.size()),c=key.compare(0,std::min(l,split),a,0,std::min(l,split));
            if(!c&&l>split)c=key.compare(split,l-split,voice(y&16383),0,l-split);
            if(!c)c=n-k;
            if(!c)return y;
            if(c<0)hi=mid;else lo=mid+1;
        }
        return 0;
    }
    unsigned item(unsigned h,const std::string& key,int n)const{
        unsigned y=start(h,key,n);
        if(y||n<2)return y;
        y=start(h,key,n-1);
        if(!y)return 0;
        const auto& a=voice(y>>14);
        char next=n<=int(a.size())?a.at(n-1):voice(y&16383).at(n-1-a.size());
        return next==key.at(n-1)?y|held:0;
    }
    unsigned lookup(unsigned h,const std::string& key)const{
        int n=int(key.size());unsigned y=item(h,key,n);if(y||!wildcard)return y;
        y=item(common,key,n);if(!y)return 0;
        if((y&held)?item(h,key,n-1):item(h,spell(y),n+1))return 0;
        return y|shared;
    }
};
Slot::Slot(Slice b):p(new Impl(b)){}
Slot::~Slot()=default;
Offer Slot::suggest(const Text& ctx,const std::string& key,const Text& a,const Text& b,bool sensitive)const{
    if(sensitive||key.empty()||key.size()>11||key.find_first_not_of("abcdefghijklmnopqrstuvwxyz")!=std::string::npos)return {};
    unsigned h=0;
    if(!ctx.empty()&&ctx.back()>=0x4e00&&ctx.back()<=0x9fff)h=ctx.back()-0x4dff;
    const unsigned value=p->lookup(h,key),y=value&mask;if(!y)return {};
    Text term{p->surface(y>>14),p->surface(y&16383)};
    if(term==a||term==b)return {};
    auto spelling=p->spell(y);
    if(spelling.size()<=key.size()||spelling.compare(0,key.size(),key)!=0)return {};
    return {term,spelling,bool(value&held),bool(value&shared)};
}
int Slot::verify()const{
    int checked=0;
    need(p->num(p->groups+4*(common-1))==p->num(p->groups+4*common));
    for(unsigned h=0;h<=common;++h){
        unsigned lo=p->num(p->groups+4*h),hi=p->num(p->groups+4*(h+1));need(lo<=hi&&hi<=records);
        for(unsigned i=lo;i<hi;i++){
            auto v=p->num(p->rows+4*i),y=v&mask,n=v>>28;auto code=p->spell(y);
            need(n>=1&&n+2<=code.size());
            for(unsigned j=0;j<2;j++){
                need(p->lookup(h==common?h-1:h,code.substr(0,n+j))==(y|(h==common?shared:0)|(j?held:0)));
                ++checked;
            }
        }
    }
    return checked;
}
}
