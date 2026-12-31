#pragma once
#include <stdint.h>
/* Data observed before choosing a full-code candidate. Family is 1..count.
   All text is caller-supplied UTF16. Entry [0] of the family is unused.
   These rows belong to public replay only. Do not serialize personal contexts. */
typedef struct {
 int32_t scale[65],before[5],context[24],shown,active,usable,moves[3];
 int64_t nanos[4];
 int32_t count,rank[24],personal[24],survival[24],position[3],cue[2];
 int16_t lift[4][25];
 uint16_t member[24][3],menu[12][33];
 int32_t scores[5][69];
 float state[448];
} Observed25;
