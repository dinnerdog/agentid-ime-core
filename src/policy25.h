#pragma once
#include "contrast25.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* The caller owns all memory. The package is immutable and must remain mapped.
   Public little-endian asset files must be verified before opening them.
   A model is shareable among threads. Never share a workspace or a session. */
enum { PC25_TREES=7,PC25_FULL=252,PC25_MEMORY=420 };
typedef struct {
 const int32_t *blob;
 const PC25Spell *vocabulary;
 const void *cues;
 int32_t count,keys,bytes,offset[7],logo;
} PC25Model;
typedef struct {
 int32_t rows0[PC25_BOARD*PC25_FEATURES];
 int32_t rows1[PC25_BOARD*PC25_RICH];
 int32_t rows2[PC25_BOARD*PC25_FULL],choice[PC25_MEMORY];
} PC25Workspace;
/* PC25Session stores ONE spelling. Undo belongs to the most recent change
   only. A multi-code owner calls pc25_finish on the prior undo when moving
   on, and must coordinate the underlying v24 lesson and its undo. */
typedef struct {PC25Trace trace;uint16_t code;} PC25Lesson;
typedef struct {PC25Lesson current,previous;int32_t undo;} PC25Session;
typedef struct {
 int32_t h,t,head,tip,utility,utility_tip,visible[5];
 int32_t p[30],path[30],bid[30],utility_bid[30];
} PC25Result;
/* On failure/disabled return 0. Keep the old host output.
   blob bytes are rules.bin, vocab bytes population.bin, index bytes suffix.bin.
   byte counts include all headers. */
PC25_API int pc25_open(PC25Model*,const void*blob,size_t bytes,
 const void*vocab,size_t vocab_bytes,const void*index,size_t index_bytes);
PC25_API int pc25_teach(PC25Session*,const PC25Model*,int code,int slot,
 const int16_t *logits,int enabled);
PC25_API int pc25_undo(PC25Session*);
PC25_API void pc25_finish(PC25Session*);
PC25_API void pc25_reset(PC25Session*);
PC25_API int pc25_apply(const PC25Model*,const PC25Lesson*,const PC25Query*,
 const int16_t *last5,const Observed25*,PC25Workspace*,PC25Result*,int enabled);
/* The returned UTF-16 word is owned by Observed25. Null for absent hint. */
PC25_API const uint16_t*pc25_word(const Observed25*,int slot);
/* Sizes in order model, workspace, session, result, observation, query. */
PC25_API int pc25_size(int which);
#ifdef __cplusplus
}
#endif
