#pragma once
#include <stdint.h>
#include <stddef.h>
#include "../../aid25.h"

#ifdef __cplusplus
extern "C" {
#endif

uint64_t aid25_ios_headroom(void);
int aid25_ios_prefix(const void *table, size_t bytes, uint16_t last_han,
                     const char *pin, uint16_t word[2], char spelling[16]);

#ifdef __cplusplus
}
#endif
