#pragma once
#include "contrast25.h"
#include <cstddef>
#include <cstdint>
struct PC25Cue {
 uint64_t key;
 int16_t bonus,penalty;
 uint8_t pos,neg,weight,count;
};
static_assert(sizeof(PC25Cue)==16,"cue size");
enum {PC25_CUE=44,PC25_WIDTH=PC25_RICH+PC25_CUE};
inline uint64_t pc25_suffix(int key,const uint16_t* left,int length){
 return (uint64_t(key)<<48)|(uint64_t(left[15])<<32)|(length>=2?uint64_t(left[14])<<16:0)|(length>=3?left[13]:0);
}
#ifdef __cplusplus
extern "C" {
#endif
PC25_API int pc25_cue(const PC25Cue* index,int size,const PC25Query* q,const PC25Menu*m,
   const int32_t* original,int32_t* out,int capacity,int enabled);
PC25_API int pc25_join(int n,const PC25Cue* index,int size,const PC25Query* q,const PC25Menu*m,
   const int32_t* original,int32_t* out,int capacity);
#ifdef __cplusplus
}
#endif
