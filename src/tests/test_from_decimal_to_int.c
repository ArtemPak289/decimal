#include "test.h"

START_TEST(s21_from_decimal_to_int_1) {
  int temp = 256;
  s21_decimal value_1 = {{0, 0, 1, 0}};
  int return_value = s21_from_decimal_to_int(value_1, &temp);
  ck_assert_int_eq(return_value, 1);
}
END_TEST

START_TEST(s21_from_decimal_to_int_2) {
  int src = 0;
  int temp;
  s21_decimal value = {{0, 0, 0, 0}};
  int return_value = s21_from_decimal_to_int(value, &temp);
  ck_assert_int_eq(temp, src);
  ck_assert_int_eq(return_value, 0);
}
END_TEST

START_TEST(s21_from_decimal_to_int_3) {
  int src = 0;
  int temp;
  s21_decimal value = {{0, 0, 0, MINUS}};
  int return_value = s21_from_decimal_to_int(value, &temp);
  return_value = (src == temp);
  ck_assert_int_eq(return_value, 1);
}
END_TEST

START_TEST(s21_from_decimal_to_int_4) {
  int src = 133;
  int temp;
  s21_decimal value = {{0x85, 0, 0, 0}};
  int return_value = s21_from_decimal_to_int(value, &temp);
  ck_assert_int_eq(temp, src);
  ck_assert_int_eq(return_value, 0);
}
END_TEST

START_TEST(s21_from_decimal_to_int_5) {
  unsigned long long src = 65535;
  int temp;
  s21_decimal value = {{0x0000FFFF, 0x00000000, 0x00000000, 0}};
  int return_value = s21_from_decimal_to_int(value, &temp);
  ck_assert_int_eq(temp, src);
  ck_assert_int_eq(return_value, 0);
}
END_TEST


START_TEST(scaled_integer) {
  s21_decimal value = {{12399, 0, 0, MINUS | (2u << 16)}};
  int result;
  ck_assert_int_eq(s21_from_decimal_to_int(value, &result), SUCCESS);
  ck_assert_int_eq(result, -123);
  value = (s21_decimal){{0, 1, 0, 1u << 16}};
  ck_assert_int_eq(s21_from_decimal_to_int(value, &result), SUCCESS);
  ck_assert_int_eq(result, 429496729);
}
END_TEST

START_TEST(integer_limits) {
  s21_decimal value;
  int result;
  ck_assert_int_eq(s21_from_int_to_decimal(INT32_MIN, &value), SUCCESS);
  ck_assert_int_eq(s21_from_decimal_to_int(value, &result), SUCCESS);
  ck_assert_int_eq(result, INT32_MIN);
  value.bits[3] = 0;
  ck_assert_int_eq(s21_from_decimal_to_int(value, &result), FAULT);
  ck_assert_int_eq(s21_from_float_to_decimal(1, NULL), FAULT);
  ck_assert_int_eq(s21_from_decimal_to_float(value, NULL), FAULT);
}
END_TEST

START_TEST(negative_whole_floor) {
  s21_decimal value = {{200, 0, 0, MINUS | (2u << 16)}};
  s21_decimal result;
  ck_assert_int_eq(s21_floor(value, &result), SUCCESS);
  ck_assert_uint_eq(result.bits[0], 2);
  ck_assert_uint_eq(result.bits[3], MINUS);
}
END_TEST

START_TEST(scaled_zero_product) {
  s21_decimal small = {{1, 0, 0, 28u << 16}}, result;
  ck_assert_int_eq(s21_mul(small, small, &result), OK);
  ck_assert(verification_zero(result));
}
END_TEST

Suite *test_from_decimal_to_int(void) {
  Suite *s = suite_create("=S21_FROM_DECIMAL_TO_INT=");
  TCase *tc = tcase_create("from_decimal_to_int_tc");

  tcase_add_test(tc, scaled_integer);
  tcase_add_test(tc, integer_limits);
  tcase_add_test(tc, negative_whole_floor);
  tcase_add_test(tc, scaled_zero_product);
  tcase_add_test(tc, s21_from_decimal_to_int_1);
  tcase_add_test(tc, s21_from_decimal_to_int_2);
  tcase_add_test(tc, s21_from_decimal_to_int_3);
  tcase_add_test(tc, s21_from_decimal_to_int_4);
  tcase_add_test(tc, s21_from_decimal_to_int_5);

  suite_add_tcase(s, tc);
  return s;
}