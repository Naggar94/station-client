#ifndef BYTE_ORDER_H
#define BYTE_ORDER_H


#include <float.h>
#include <stdint.h>
#include <string.h>

static inline void write_u16_be(uint8_t *dst, uint16_t val) {
    dst[0] = (uint8_t)((val >> 8) & 0xFFU);
    dst[1] = (uint8_t)(val & 0xFFU);
}

static inline void write_u32_be(uint8_t *dst, uint32_t val) {
    dst[0] = (uint8_t)((val >> 24) & 0xFFU);
    dst[1] = (uint8_t)((val >> 16) & 0xFFU);
    dst[2] = (uint8_t)((val >> 8) & 0xFFU);
    dst[3] = (uint8_t)(val & 0xFFU);
}

static inline void write_u64_be(uint8_t *dst, uint64_t val) {
    dst[0] = (uint8_t)((val >> 56) & 0xFFU);
    dst[1] = (uint8_t)((val >> 48) & 0xFFU);
    dst[2] = (uint8_t)((val >> 40) & 0xFFU);
    dst[3] = (uint8_t)((val >> 32) & 0xFFU);
    dst[4] = (uint8_t)((val >> 24) & 0xFFU);
    dst[5] = (uint8_t)((val >> 16) & 0xFFU);
    dst[6] = (uint8_t)((val >> 8) & 0xFFU);
    dst[7] = (uint8_t)(val & 0xFFU);
}

static inline void write_u16_le(uint8_t *dst, uint16_t value)
{
    dst[0] = (uint8_t)(value & 0xFF);
    dst[1] = (uint8_t)(value >> 8);
}

static inline void write_u32_le(uint8_t *dst, uint32_t value)
{
    dst[0] = (uint8_t)(value & 0xFF);
    dst[1] = (uint8_t)((value >> 8) & 0xFF);
    dst[2] = (uint8_t)((value >> 16) & 0xFF);
    dst[3] = (uint8_t)((value >> 24) & 0xFF);
}

static inline void write_u64_le(uint8_t *dst, uint64_t value)
{
    dst[0] = (uint8_t)(value & 0xFF);
    dst[1] = (uint8_t)((value >> 8) & 0xFF);
    dst[2] = (uint8_t)((value >> 16) & 0xFF);
    dst[3] = (uint8_t)((value >> 24) & 0xFF);
    dst[4] = (uint8_t)((value >> 32) & 0xFFU);
    dst[5] = (uint8_t)((value >> 40) & 0xFFU);
    dst[6] = (uint8_t)((value >> 48) & 0xFFU);
    dst[7] = (uint8_t)((value >> 56) & 0xFFU);
}

static inline uint16_t read_u16_be(const uint8_t *src) {
    return (uint16_t)(((uint16_t)src[0] << 8) | (uint16_t)src[1]);
}

static inline uint32_t read_u32_be(const uint8_t *src) {
    return ((uint32_t)src[0] << 24)
         | ((uint32_t)src[1] << 16)
         | ((uint32_t)src[2] << 8)
         | (uint32_t)src[3];
}

static inline uint64_t read_u64_be(const uint8_t *src) {
    return ((uint64_t)src[0] << 56)
         | ((uint64_t)src[1] << 48)
         | ((uint64_t)src[2] << 40)
         | ((uint64_t)src[3] << 32)
         | ((uint64_t)src[4] << 24)
         | ((uint64_t)src[5] << 16)
         | ((uint64_t)src[6] << 8)
         | (uint64_t)src[7];
}

static inline uint16_t read_u16_le(const uint8_t *src) {
    return (uint16_t)((uint16_t)src[0] | ((uint16_t)src[1] << 8));
}

static inline uint32_t read_u32_le(const uint8_t *src) {
    return (uint32_t)src[0]
         | ((uint32_t)src[1] << 8)
         | ((uint32_t)src[2] << 16)
         | ((uint32_t)src[3] << 24);
}

static inline uint64_t read_u64_le(const uint8_t *src) {
    return (uint64_t)src[0]
         | ((uint64_t)src[1] << 8)
         | ((uint64_t)src[2] << 16)
         | ((uint64_t)src[3] << 24)
         | ((uint64_t)src[4] << 32)
         | ((uint64_t)src[5] << 40)
         | ((uint64_t)src[6] << 48)
         | ((uint64_t)src[7] << 56);
}

_Static_assert(sizeof(float) == sizeof(uint32_t), "float32 decoding requires 32-bit float");
_Static_assert(FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128,
               "float32 decoding requires IEEE 754 binary32");

static inline float read_f32_le(const uint8_t *src) {
    uint32_t bits = read_u32_le(src);
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

#endif /* BYTE_ORDER_H */
