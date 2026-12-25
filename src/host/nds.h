// Camada minima para compilar dsi/source/hw.c no PC
#pragma once
#include <stdint.h>
#include <stdlib.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef int8_t s8;typedef int16_t s16;typedef int32_t s32;typedef int64_t s64;typedef uint64_t u64;
#define DTCM_BSS
#define ITCM_CODE
#define ALIGN(n) __attribute__((aligned((n)>4096?4096:(n))))
#define DC_FlushAll() ((void)0)
#define IC_InvalidateAll() ((void)0)
static inline u32 cpuGetTiming(void){return 0;}
#define DC_FlushRange(a,b) ((void)0)
#define FIFO_USER_01 8
