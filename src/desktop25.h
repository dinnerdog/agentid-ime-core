#pragma once
#include "policy25.h"
/* Windows x64 research adapter. Only the full-spelling branch is assessed.
   Never share a mutable handle across threads. Call undo to forget all state.
   Timestamps for the host, current context, short view and policy are wall
   durations within mobile25_evaluate in nanoseconds. No file contains keystrokes. */
typedef struct {
 Observed25 observation;
 PC25Result result;
 PC25Query query;
 int16_t narrow[52];
 int32_t got;
 int64_t nanos[4];
} Win25Observation;
#ifdef __cplusplus
extern "C" {
#endif
PC25_API void* mobile25_open(const char*folder,int with_model);
PC25_API int mobile25_size(void);
PC25_API int mobile25_find(void*,const char16_t *pin,const char16_t*word,int enabled);
PC25_API int mobile25_teach(void*,const char16_t *pin,const char16_t*word,const char16_t*before,int enabled);
PC25_API int mobile25_evaluate(void*,const char16_t *pin,const char16_t*left,int age,int enabled,Win25Observation*);
PC25_API int mobile25_undo(void*);
PC25_API void mobile25_close(void*);
#ifdef __cplusplus
}
#endif
