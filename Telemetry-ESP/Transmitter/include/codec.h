#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

inline float safe_float(float v) {
    return (isnan(v) || isinf(v)) ? 0.0f : v;
}

inline uint16_t to_f16(float f) {
    uint32_t x;
    memcpy(&x, &f, 4);
    uint16_t sign = (uint16_t)((x >> 16) & 0x8000);
    int32_t  exp  = (int32_t)((x >> 23) & 0xFF) - 127 + 15;
    uint32_t mant = x & 0x7FFFFF;
    if (exp <= 0)  return sign;
    if (exp >= 31) return sign | 0x7C00;
    return sign | ((uint16_t)(exp << 10)) | (uint16_t)(mant >> 13);
}

inline float f16_to_f32(uint16_t h) {
    uint32_t sign = (uint32_t)(h >> 15);
    uint32_t exp  = (h >> 10) & 0x1F;
    uint32_t mant = h & 0x3FF;
    uint32_t f;
    if      (exp == 0)  f = (sign << 31);
    else if (exp == 31) f = (sign << 31) | 0x7F800000 | (mant << 13);
    else                f = (sign << 31) | ((exp + 127 - 15) << 23) | (mant << 13);
    float result;
    memcpy(&result, &f, 4);
    return result;
}
