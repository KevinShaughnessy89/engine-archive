#pragma once
#include "core/PrecompiledHeader.hpp"

#include <stddef.h>  // for size_t
#include <stdint.h>  // for int32_t

#ifdef __cplusplus
extern "C" {
#endif

int32_t modelLoad(const char* path);

int32_t infer(const float* input, size_t inputLength, float* output, size_t outputLength) {return 0;}

#ifdef __cplusplus
}
#endif
