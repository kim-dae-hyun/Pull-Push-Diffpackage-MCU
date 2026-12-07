#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "lz4.h"

#ifdef __cplusplus
extern "C"
{
#endif
#ifndef uint32_t
	typedef unsigned int       uint32_t;
#endif
	extern uint16_t msp_compress(const void *src, void *dst, uint16_t length);
	extern uint16_t msp_decompress(const void *src, void *dst, uint16_t length);

#ifdef __cplusplus
}
#endif
