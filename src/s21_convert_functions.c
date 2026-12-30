#include <limits.h>
#include <math.h>

#include "s21_decimal.h"
#include "s21_utils.h"

int s21_from_int_to_decimal(int src, s21_decimal *dst) {
  if (!dst) return FAULT;
  SET_ZERO(*dst);
  // Negate in the unsigned domain so INT_MIN is representable.
  dst->bits[0] = src < 0 ? 0u - (unsigned)src : (unsigned)src;
  if (src < 0) SET_MINUS(dst);
  return SUCCESS;
}

int s21_from_decimal_to_int(s21_decimal src, int *dst) {
  if (!dst || check_broken(src) || take_exp(src) > MAX_EXP) return FAULT;
  int negative = (src.bits[3] & MINUS) != 0;
  int scale = take_exp(src);
  while (scale-- && !verification_zero(src)) exp_reduction(&src);
  unsigned limit = (unsigned)INT_MAX + negative;
  if (src.bits[2] || src.bits[1] || src.bits[0] > limit) return FAULT;

  if (src.bits[0] > INT_MAX)
    *dst = INT_MIN;
  else
    *dst = negative ? -(int)src.bits[0] : (int)src.bits[0];
  return SUCCESS;
}

int s21_from_float_to_decimal(float src, s21_decimal *dst) {
  if (!dst) return FAULT;
  SET_ZERO(*dst);
  if (src == 0) return SUCCESS;
  double magnitude = fabs((double)src);
  if (!isfinite(src) || magnitude >= 0x1p96 || magnitude < 1e-28)
    return FAULT;

  int scale = 0;
  // Preserve the source float's precision without type punning.
  while (scale < MAX_EXP && magnitude < 0x1p23) {
    magnitude *= 10;
    scale++;
  }
  magnitude = round(magnitude);
  while (scale && fmod(magnitude, 10.0) == 0) {
    magnitude /= 10;
    scale--;
  }
  for (int i = 0; i < 3; ++i) {
    dst->bits[i] = (unsigned)fmod(magnitude, 0x1p32);
    magnitude = floor(magnitude / 0x1p32);
  }
  set_exp(dst, scale);
  if (src < 0) SET_MINUS(dst);
  return SUCCESS;
}

int s21_from_decimal_to_float(s21_decimal src, float *dst) {
  if (!dst || check_broken(src) || take_exp(src) > MAX_EXP) return FAULT;
  double value = 0;
  for (int i = 2; i >= 0; --i) value = value * 0x1p32 + src.bits[i];
  *dst = (float)(value / pow(10.0, take_exp(src)));
  if (src.bits[3] & MINUS) *dst = -*dst;
  return SUCCESS;
}
