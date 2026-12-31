#pragma once
#include <stddef.h>
#include <stdint.h>
#include "features25.h"
#ifdef __cplusplus
extern "C" {
#endif
enum {PC25_EDGE=56};
typedef struct {
 uint32_t key,total,first,both;
 uint16_t pair[2][4];
} PC25Public;
typedef struct {
 uint16_t anchor[2],left[16],confirmed[2][4];
 int32_t word,age,rank,before,prob,path;
} PC25Carry;
typedef struct {
 int32_t have_public,same1,same2,freq;
 uint16_t proposed[2][4];
 int32_t description[PC25_EDGE];
} PC25Link;
typedef struct {
 int32_t promote,short_only,value,estimated[4];
 uint16_t offer[2][4];
} PC25Suggestion;
typedef struct {
 const int32_t *params;
 const PC25Public *table;
 int32_t size,offset[4],version;
} PC25Chain;
/* Separate opt-in experiment. Returns a possible two-word DISPLAY only.
   Pass a previously confirmed anchor and next pair, with current evidence.
   If unavailable, retain the host. Never pass future characters from this event.
   A no-memory fallback stays with the host and can omit this module entirely. */
PC25_API int pc25_link(const PC25Public*,int n,const PC25Carry*,PC25Link*,int enabled);
PC25_API int pc25_encode_chain(const PC25Public*,int n,const PC25Carry*,int count,PC25Link*);
PC25_API int pc25_open_chain(PC25Chain*,const void*words,size_t bytes,
                   const void*trees,size_t len);
PC25_API int pc25_offer_chain(const PC25Chain*,const PC25Carry*,PC25Suggestion*,int enabled);
/* Typed follow-up actor for exact matches to past codes. 0 = retain, 1 = recover.
   mode 0 is off, 1 is limited to a verified top-3 item, 2 allows restoration.
   aligned_prefix means the typed choices so far reproduce the prior prefix. */
PC25_API int pc25_restore(int mode,int enabled,int aligned_prefix,int visible_rank,
 const char *incoming,int typed,const char *earlier,int stored);
#ifdef __cplusplus
}
#endif
