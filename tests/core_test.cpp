// Standalone, synthetic tests only. No trained weights or user examples.
#include "policy25.h"
#include "cues25.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdio>
#include <numeric>
#include <cstring>
static int checks=0;
#define CHECK(expr) do { ++checks; if(!(expr)){std::fprintf(stderr,"failed at %d: %s\n",__LINE__,#expr);return 1;} } while(0)
int main(){
    // Seven constant single-leaf trees test the complete scoring path with
    // deterministic inputs. These deliberately carry no learned decisions.
    std::array<int32_t,20+7*7> blob{0x35444941,2501,69,3,1,7,0,0,0,0,0,20};
    for(int i=0;i<7;++i){
        auto p=blob.data()+20+7*i;
        p[0]=p[1]=p[2]=1;p[3]=-1;
    }
    PC25Spell words[3]{};
    for(int i=1;i<3;++i){
        auto &w=words[i];
        w.official=w.n=3;w.letters=6;
        for(int n=0;n<3;++n){
            w.word[n][0]=uint16_t(0x4e00+n);w.word[n][1]=0x4e03;
            w.support[n]=w.freq[n]=3-n;
        }
    }
    const PC25Cue cue{1};
    PC25Model model{};
    auto open=[&](){return pc25_open(&model,blob.data(),sizeof(blob),words,sizeof(words),&cue,sizeof(cue));};
    blob[0]=0;CHECK(!open());blob[0]=0x35444941;
    blob[23]=700;CHECK(!open());blob[23]=-1;
    CHECK(open()==1);
    PC25Session lesson{};
    int16_t logits[52]={112,128,72};
    CHECK(!pc25_teach(&lesson,&model,1,1,logits,0));
    CHECK(!pc25_teach(&lesson,&model,1,4,logits,1));
    CHECK(pc25_teach(&lesson,&model,1,1,logits,1));
    CHECK(!pc25_teach(&lesson,&model,2,1,logits,1));
    CHECK(pc25_teach(&lesson,&model,1,3,logits,1));
    CHECK(pc25_undo(&lesson)&&!pc25_undo(&lesson));
    CHECK(lesson.current.trace.teacher==1);
    pc25_finish(&lesson);
    CHECK(!pc25_undo(&lesson));
    Observed25 obs{};
    obs.count=obs.shown=3;obs.active=obs.usable=1;
    for(int i=0;i<3;++i){
        obs.rank[i]=i;
        std::copy_n(words[1].word[i],2,obs.member[i]);
        std::copy_n(words[1].word[i],2,obs.menu[i]);
        obs.context[i]=(3-i)*100000;
    }
    CHECK(pc25_word(&obs,1)==obs.member[0]);
    CHECK(pc25_word(&obs,27)==obs.menu[2]);
    CHECK(!pc25_word(&obs,0)&&!pc25_word(&obs,4)&&!pc25_word(&obs,30));
    PC25Query q{};q.key=1;q.teacher=1;q.age=1;
    std::copy_n(logits,52,q.logits);
    PC25Workspace work{};PC25Result out{};
    auto evaluate=[&](int allow){return pc25_apply(&model,&lesson.current,&q,logits,&obs,&work,&out,allow);};
    CHECK(!evaluate(1));
    for(int i=11;i<16;++i)q.left[i]=uint16_t(0x4ef0+i);
    CHECK(!evaluate(0));
    CHECK(evaluate(1)==1);
    CHECK(out.h==1&&out.t==1&&out.p[1]==500000);
    CHECK(std::abs(std::accumulate(out.p,out.p+30,0)-1000000)<=2);
    PC25Workspace blank{};
    CHECK(!std::memcmp(&work,&blank,sizeof(work)));
    q.age=0;CHECK(!evaluate(1));CHECK(!out.tip&&!out.head);
    q.age=1;q.left[15]=64;CHECK(!evaluate(1));
    pc25_reset(&lesson);
    PC25Session empty{};CHECK(!std::memcmp(&lesson,&empty,sizeof(empty)));
    CHECK(!evaluate(1));
    std::printf("%d checks passed\n",checks);
}

