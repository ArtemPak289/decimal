#include "s21_utils.h"

#include "s21_decimal.h"

TBool find_bit(s21_decimal value, int bit) {
  int index = bit / MAX_BIT;
  unsigned int mask = 1u << (bit % MAX_BIT);
  return (value.bits[index] & mask) ? TRUE : FALSE;
}

void set_bit(s21_decimal *value, int bit) {
  int index = bit / MAX_BIT;
  unsigned int mask = 1u << (bit % MAX_BIT);
  value->bits[index] |= mask;
}

TBool shift_bit_left(s21_decimal *decimal, int n) {
  TBool flag = TRUE;
  int count = 0;
  while (count < n && flag) {
    if (find_bit(*decimal, (TOTAL_BITS - 1))) flag = FALSE;
    for (int i = TOTAL_BYTES - 2; i >= 0; i--) {
      decimal->bits[i] <<= 1;
      if (i > 0) {
        int hrbit =
            ((i - 1) * MAX_BIT) + (MAX_BIT - 1);  // старший бит в правом байте
        if (find_bit(*decimal, hrbit)) set_bit(decimal, hrbit + 1);
      }
    }
    count++;
  }
  return flag;
}

s21_decimal abs_decimal(s21_decimal value) {
  value.bits[3] &= ~MINUS;
  return value;
}

void sub_decimals(s21_decimal value_1, s21_decimal value_2,
                  s21_decimal *result) {
  s21_decimal min_value, max_value;
  if (s21_is_greater(value_1, value_2)) {
    max_value = value_1;
    min_value = value_2;
  } else {
    max_value = value_2;
    min_value = value_1;
  }

  int temp_one = 0;
  for (int index = 0; index < TOTAL_BYTES - 1; index++) {
    for (int bit = 0; bit < MAX_BIT; bit++) {
      TBool larger_bit = find_bit(max_value, bit + (index * MAX_BIT));
      TBool smaller_bit = find_bit(min_value, bit + (index * MAX_BIT));
      int dif = larger_bit - smaller_bit - temp_one;

      if (dif == 0)
        temp_one = 0;
      else if (dif == 1) {
        set_bit(result, bit + (index * MAX_BIT));
        temp_one = 0;
      } else if (dif == -1) {
        set_bit(result, bit + (index * MAX_BIT));
        temp_one = 1;
      } else if (dif == -2)
        temp_one = 1;
    }
  }
}

int take_exp(s21_decimal value) { return (value.bits[3] & EXP) >> 16; }

void set_exp(s21_decimal *dst, int scale) {
  dst->bits[3] &= ~EXP;
  dst->bits[3] |= (EXP & ((unsigned)scale << 16));
}

void normal_form_exp(s21_decimal *value_1, s21_decimal *value_2) {
  int exp_1, exp_2;
  exp_1 = take_exp(*value_1);
  exp_2 = take_exp(*value_2);

  if (exp_1 != exp_2) {
    for (int i = 0; i < abs(exp_1 - exp_2); i++)
      if (exp_1 > exp_2) {
        if (0 == exp_increase(value_2)) exp_reduction(value_1);
      } else {
        if (0 == exp_increase(value_1)) exp_reduction(value_2);
      }
  }
}

// Work in base 2^32. Commit only when the complete coefficient fits.
TBool exp_increase(s21_decimal *value) {
  int scale = take_exp(*value);
  if (scale >= MAX_EXP) return FALSE;
  s21_decimal next = *value;
  uint64_t carry = 0;
  for (int i = 0; i < 3; ++i) {
    uint64_t word = (uint64_t)value->bits[i] * 10 + carry;
    next.bits[i] = (unsigned)word;
    carry = word >> 32;
  }
  if (carry) return FALSE;
  set_exp(&next, scale + 1);
  *value = next;
  return TRUE;
}

int exp_reduction(s21_decimal *value) {
  int scale = take_exp(*value);
  if (!scale) return -1;
  uint64_t remainder = 0;
  for (int i = 2; i >= 0; --i) {
    uint64_t word = (remainder << 32) | value->bits[i];
    value->bits[i] = (unsigned)(word / 10);
    remainder = word % 10;
  }
  set_exp(value, scale - 1);
  return (int)remainder;
}

s21_decimal divide(s21_decimal value_1, s21_decimal value_2,
                   s21_decimal *result) {
  s21_decimal remainder;
  SET_ZERO(remainder);

  for (int i = (TOTAL_BITS - 1); i >= 0; i--) {
    shift_bit_left(&remainder, 1);
    shift_bit_left(result, 1);
    if (find_bit(value_1, i)) set_bit(&remainder, 0);
    if (s21_is_greater_or_equal(remainder, abs_decimal(value_2))) {
      set_bit(result, 0);
      s21_sub(remainder, abs_decimal(value_2), &remainder);
    }
  }
  return remainder;
}