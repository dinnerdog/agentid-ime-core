#pragma once
#include "features25.h"
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum {PC25_RICH=208,PC25_HISTORY=180};
typedef struct {
 int8_t old[24]; uint8_t teacher,count;
} PC25Trace;
/* Feature only. Scope this trace to one spelling and one local session.
   Zeroize on privacy, reset or removal. No raw prefix is retained. */
PC25_API int pc25_record(PC25Trace* r,const int16_t* logits,int teacher,int n,int enabled);
PC25_API int pc25_extend(const PC25Spell*s,const PC25Query*q,const PC25Menu*m,
    const PC25Trace* r,const int16_t* trimmed,const int32_t* base,int32_t* out,int cap,int enabled);
PC25_API int pc25_rich(int count,const PC25Spell*bank,int nbank,
  const PC25Query*q,const PC25Menu*m,const int16_t* old,const int16_t* narrow,
  const int32_t* base,int32_t* out,int capacity);
#ifdef __cplusplus
}
#endif
