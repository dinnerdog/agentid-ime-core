#include "policy25.h"
#include <cstring>
static void erase25(void *p,size_t n){
 volatile unsigned char* ptr=static_cast<volatile unsigned char*>(p);
 while(n--)*ptr++=0;
}
int pc25_size(int w){
 switch(w){
  case 0:return sizeof(PC25Model);case 1:return sizeof(PC25Workspace);
  case 2:return sizeof(PC25Session);case 3:return sizeof(PC25Result);
  case 4:return sizeof(Observed25);case 5:return sizeof(PC25Query);
  default:return 0;
 }
}
void pc25_reset(PC25Session* s){if(s)erase25(s,sizeof(*s));}
void pc25_finish(PC25Session* s){if(s){erase25(&s->previous,sizeof(s->previous));s->undo=0;}}
int pc25_undo(PC25Session* s){
 if(!s||s->undo!=1)return 0;
 s->current=s->previous;pc25_finish(s);return 1;
}
int pc25_teach(PC25Session* s,const PC25Model*m,int k,int t,const int16_t*z,int enabled){
 if(!s||enabled!=1)return 0;
 if(!m||m->logo!=0x35444941||k<=0||k>=m->keys||!m->vocabulary)return 0;
 if(s->current.code&&k!=s->current.code)return 0;
 PC25Lesson next{};
 if(t){
  if(!z||!pc25_record(&next.trace,z,t,m->vocabulary[k].official,1))return 0;
  next.code=static_cast<uint16_t>(k);
 }
 // Explicit t=0 clears an unsupported lesson and can be undone once.
 s->previous=s->current;s->current=next;s->undo=1;erase25(&next,sizeof(next));return 1;
}
const uint16_t*pc25_word(const Observed25*f,int j){
 if(!f||j<=0||j>=30||f->count<2||f->count>24||f->shown<3||f->shown>12)return nullptr;
 if(j<=24)return j<=f->count&&f->member[j-1][2]==0?f->member[j-1]:nullptr;
 return j-25<f->shown&&f->menu[j-25][32]==0?f->menu[j-25]:nullptr;
}

