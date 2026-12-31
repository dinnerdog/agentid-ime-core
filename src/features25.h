#pragma once
#include "observation25.h"
#include <stdint.h>
#if defined(_WIN32) && !defined(PC25_STATIC)
#define PC25_API __declspec(dllexport)
#else
#define PC25_API
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* The original family stays first. The remaining public words are
   training support only, never offers unless visible in the host top 5. */
enum {PC25_FAMILY=24, PC25_BOARD=30, PC25_WORDS=52, PC25_FEATURES=160, PC25_NODEP=72, PC25_NOM=100};
typedef struct {
 uint16_t word[PC25_WORDS][2];
 int32_t support[PC25_WORDS],freq[PC25_WORDS];
 int32_t n,official,letters;
} PC25Spell;
typedef struct {
 uint16_t left[16];      /* left padded with zero, most recent last */
 int16_t logits[PC25_WORDS]; /* within-spelling scores at 1/512 */
 int32_t key,teacher,age; /* teacher is 1-based */
} PC25Query;
typedef struct {
 int32_t h,t,board[5],legal[PC25_BOARD],rank[PC25_BOARD];
 int32_t lexical[PC25_BOARD],context[PC25_BOARD],word[PC25_BOARD];
} PC25Menu;
/* No state is retained. A caller with a private or unsupported input should
   bypass the host prior to invoking either model. Return 0 to abstain. */
PC25_API int pc25_describe(const PC25Spell*s,const PC25Query*q,const Observed25* f,
              PC25Menu*m,int32_t*rows,int capacity,int enabled);
PC25_API int pc25_many(int n,const PC25Spell*bank,int size,const PC25Query* q,
           const Observed25* f,PC25Menu* menu,int32_t* rows,int capacity);
#ifdef __cplusplus
}
#endif
