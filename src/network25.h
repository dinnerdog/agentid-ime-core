#pragma once
#include "policy25.h"
#ifdef __cplusplus
extern "C" {
#endif
/* One handle per keyboard instance. The caller retains the ONNX byte range
   and the little-endian 65,536-element integer input alphabet until close.
   Never invoke this model on a private field. No network is required. */
PC25_API void* pc25_net_load(const void*onnx,size_t bytes,const uint16_t*alphabet,size_t n);
PC25_API int pc25_net_view(void*handle,const uint16_t *left,int count,int code,
  int16_t *out52,int enabled);
PC25_API void pc25_net_close(void*handle);
#ifdef __cplusplus
}
#endif
