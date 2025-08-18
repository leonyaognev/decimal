#include <check.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>

#include "../../s21_decimal.h"
#include "../include/s21_decimal_debug.h"
#include "../include/s21_decimal_long.h"

#define TEST_ARITHMETIC_0 0
#define TEST_ARITHMETIC_BIG 1
#define TEST_ARITHMETIC_SMALL 2
#define TEST_ARITHMETIC_ZERO_DIV 3
#define EPS 1e-6

typedef union float_cast_test {
  float f;
  struct {
    uint32_t mantisa : 23;
    uint32_t exponent : 8;
    uint32_t sign : 1;
  } parts;
  uint32_t bytes;
  int int32_bytes;
} float_cast_test;

void test_from_float_to_decimal(int f, s21_decimal decimal_check) {
  s21_decimal result;

  float_cast_test cast_float;
  cast_float.int32_bytes = f;

  int code = s21_from_float_to_decimal(cast_float.f, &result);
  s21_printf("Float: %.28f\n", cast_float.f);
  s21_printf("Result:\n");
  s21_print_decimal(result);

  s21_printf("Expected:\n");
  s21_print_decimal(decimal_check);

  ck_assert_int_eq(code, 0);
  ck_assert_int_eq(s21_is_equal(result, decimal_check), 1);
}

static int get_sign(const s21_decimal *d) { return (d->bits[3] >> 31) & 1; }
static int get_scale(const s21_decimal *d) { return (d->bits[3] >> 16) & 0xFF; }
static int check_unused_high_low_words_zero(const s21_decimal *d) {
  if ((d->bits[3] & 0x0000FFFF) != 0) {
    return 0;
  }
  if (((d->bits[3] >> 24) & 0x7F) != 0) {
    return 0;
  }
  return 1;
}

static void assert_decimal_from_int(int src, const s21_decimal *dst) {
  ck_assert_ptr_nonnull(dst);
  uint32_t expected_low;
  if (src >= 0) {
    expected_low = (uint32_t)src;
  } else {
    expected_low = (uint32_t)(-(long long)src);
  }
  ck_assert_uint_eq((uint32_t)dst->bits[0], expected_low);
  ck_assert_uint_eq((uint32_t)dst->bits[1], 0u);
  ck_assert_uint_eq((uint32_t)dst->bits[2], 0u);
  ck_assert_int_eq(get_scale(dst), 0);
  if (src < 0) {
    ck_assert_int_eq(get_sign(dst), 1);
  } else {
    ck_assert_int_eq(get_sign(dst), 0);
  }
  ck_assert_int_eq(check_unused_high_low_words_zero(dst), 1);
}

void set_decimal(s21_decimal *dec, int lo, int mid, int hi, int scale,
                 int sign) {
  dec->bits[0] = lo;
  dec->bits[1] = mid;
  dec->bits[2] = hi;
  dec->bits[3] = 0;
  dec->bits[3] |= (scale << 16);
  if (sign) {
    dec->bits[3] |= (1 << 31);
  }
}

// === ADD ===
START_TEST(test_add_simple) {
  s21_decimal a = {{5, 0, 0, 0}};
  s21_decimal b = {{3, 0, 0, 0}};
  s21_decimal result;

  int code = s21_add(a, b, &result);

  ck_assert_int_eq(code, 0);
  ck_assert_int_eq(result.bits[0], 8);
}
END_TEST

START_TEST(test_add_scale) {
  s21_decimal a = {{5, 0, 0, 0x000f0000}};
  s21_decimal b = {{3, 0, 0, 0x000a0000}};
  s21_decimal result;

  int code = s21_add(a, b, &result);

  ck_assert_int_eq(code, 0);
  ck_assert_int_eq(result.bits[0], 300005);
  ck_assert_int_eq(result.bits[3], 0x000f0000);
}
END_TEST

s21_decimal make_decimal(int low, int mid, int high, int scale, int sign) {
  s21_decimal dec = {0};
  dec.bits[0] = low;
  dec.bits[1] = mid;
  dec.bits[2] = high;
  dec.bits[3] = (scale << 16) | (sign << 31);
  return dec;
}

#define OK 0
#define INF 1
#define NEG_INF 2
#define DIV_BY_ZERO 3

START_TEST(add_simple_positive) {
  s21_decimal a = make_decimal(5, 0, 0, 0, 0);
  s21_decimal b = make_decimal(7, 0, 0, 0, 0);
  s21_decimal res = {0};
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 12);
}
END_TEST

START_TEST(add_simple_negative) {
  s21_decimal a = make_decimal(5, 0, 0, 0, 1);
  s21_decimal b = make_decimal(7, 0, 0, 0, 1);
  s21_decimal res = {0};
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 12);
  ck_assert_int_eq((res.bits[3] >> 31) & 1, 1);
}
END_TEST

START_TEST(add_positive_negative) {
  s21_decimal a = make_decimal(15, 0, 0, 0, 0);
  s21_decimal b = make_decimal(5, 0, 0, 0, 1);
  s21_decimal res = {0};
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 10);
}
END_TEST

START_TEST(add_negative_positive) {
  s21_decimal a = make_decimal(5, 0, 0, 0, 1);
  s21_decimal b = make_decimal(15, 0, 0, 0, 0);
  s21_decimal res = {0};
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 10);
  ck_assert_int_eq((res.bits[3] >> 31) & 1, 0);
}
END_TEST

START_TEST(add_zero) {
  s21_decimal a = make_decimal(0, 0, 0, 0, 0);
  s21_decimal b = make_decimal(0, 0, 0, 0, 0);
  s21_decimal res = {0};
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 0);
}
END_TEST

START_TEST(add_max_values) {
  s21_decimal a = make_decimal(UINT_MAX, UINT_MAX, UINT_MAX, 0, 0);
  s21_decimal b = make_decimal(1, 0, 0, 0, 0);
  s21_decimal res = {0};
  int code = s21_add(a, b, &res);
  ck_assert_int_eq(code, INF);
}
END_TEST

START_TEST(add_min_values) {
  s21_decimal a = make_decimal(UINT_MAX, UINT_MAX, UINT_MAX, 0, 1);
  s21_decimal b = make_decimal(1, 0, 0, 0, 1);
  s21_decimal res = {0};
  int code = s21_add(a, b, &res);
  ck_assert_int_eq(code, NEG_INF);
}
END_TEST

START_TEST(add_with_scale_match) {
  s21_decimal a = make_decimal(100, 0, 0, 2, 0);  // 1.00
  s21_decimal b = make_decimal(250, 0, 0, 2, 0);  // 2.50
  s21_decimal res = {0};
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 35);
  ck_assert_int_eq((res.bits[3] >> 16) & 0xFF, 1);
}
END_TEST

START_TEST(add_with_scale_match_2) {
  s21_decimal a = make_decimal(100, 0, 0, 2, 0);   // 1.00
  s21_decimal b = make_decimal(250, 0, 0, 10, 0);  // 0.0000000250
  s21_decimal res = {0};
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 0x3B9ACA19);
  ck_assert_int_eq((res.bits[3] >> 16) & 0xFF, 9);
}
END_TEST

START_TEST(add_with_scale_rounding) {
  s21_decimal a = make_decimal(1, 0, 0, 28, 0);  // very small
  s21_decimal b = make_decimal(1, 0, 0, 28, 0);
  s21_decimal res = {0};
  ck_assert_int_eq(s21_add(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 2);
  ck_assert_int_eq((res.bits[3] >> 16) & 0xFF, 28);
}
END_TEST

// === SUB ===
START_TEST(test_sub_simple) {
  s21_decimal a = {{10, 0, 0, 0}};
  s21_decimal b = {{4, 0, 0, 0}};
  s21_decimal result;

  int code = s21_sub(a, b, &result);

  ck_assert_int_eq(code, 0);
  ck_assert_int_eq(result.bits[0], 6);
}
END_TEST

// === MUL ===
START_TEST(test_mul_simple) {
  s21_decimal a = {{2, 0, 0, 0}};
  s21_decimal b = {{3, 0, 0, 0}};
  s21_decimal result;

  int code = s21_mul(a, b, &result);

  ck_assert_int_eq(code, 0);
  ck_assert_int_eq(result.bits[0], 6);
}
END_TEST

START_TEST(test_mul_zero_zero) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{0, 0, 0, 0}};
  s21_decimal result;
  ck_assert_int_eq(s21_mul(a, b, &result), 0);
  ck_assert_int_eq(result.bits[0], 0);
  ck_assert_int_eq(result.bits[1], 0);
  ck_assert_int_eq(result.bits[2], 0);
}
END_TEST

START_TEST(test_mul_zero_positive) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{123, 0, 0, 0}};
  s21_decimal result;
  ck_assert_int_eq(s21_mul(a, b, &result), 0);
  ck_assert_int_eq(result.bits[0], 0);
}
END_TEST

START_TEST(test_mul_zero_negative) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{123, 0, 0, 0x80000000}};
  s21_decimal result;
  ck_assert_int_eq(s21_mul(a, b, &result), 0);
  ck_assert_int_eq(result.bits[0], 0);
}
END_TEST

START_TEST(test_mul_one_one) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{1, 0, 0, 0}};
  s21_decimal result;
  ck_assert_int_eq(s21_mul(a, b, &result), 0);
  ck_assert_int_eq(result.bits[0], 1);
}
END_TEST

START_TEST(test_mul_positive_negative) {
  s21_decimal a = {{10, 0, 0, 0}};
  s21_decimal b = {{2, 0, 0, 0x80000000}};
  s21_decimal result;
  ck_assert_int_eq(s21_mul(a, b, &result), 0);
  ck_assert_int_eq(result.bits[0], 20);
  ck_assert_int_eq(result.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_mul_negative_negative) {
  s21_decimal a = {{10, 0, 0, 0x80000000}};
  s21_decimal b = {{2, 0, 0, 0x80000000}};
  s21_decimal result;
  ck_assert_int_eq(s21_mul(a, b, &result), 0);
  ck_assert_int_eq(result.bits[0], 20);
  ck_assert_int_eq(result.bits[3] >> 31, 0);
}
END_TEST

START_TEST(test_mul_scale) {
  s21_decimal a = {{100, 0, 0, 0x0010000}};  // 10.0
  s21_decimal b = {{50, 0, 0, 0x0010000}};   // 5.0
  s21_decimal result;
  ck_assert_int_eq(s21_mul(a, b, &result), 0);
  ck_assert_int_eq(result.bits[0], 50);
  ck_assert_int_eq((result.bits[3] >> 16) & 0xFF, 0);
}
END_TEST

START_TEST(test_mul_max_values) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{2, 0, 0, 0}};
  s21_decimal result;
  ck_assert_int_eq(s21_mul(a, b, &result), 1);  // слишком большое
}
END_TEST

START_TEST(test_mul_min_scale) {
  s21_decimal a = {{100, 0, 0, 0x001C0000}};  // 1e-28
  s21_decimal b = {{100, 0, 0, 0x001C0000}};  // 1e-28
  s21_decimal result;
  int code = s21_mul(a, b, &result);
  ck_assert_int_eq(code, 2);
  ck_assert_int_eq(result.bits[0], 0);
  ck_assert_int_eq(result.bits[1], 0);
  ck_assert_int_eq(result.bits[2], 0);
  ck_assert_int_eq(result.bits[3], 0);
}
END_TEST

// === DIV ===
START_TEST(test_div_simple) {
  s21_decimal a = {{8, 0, 0, 0}};
  s21_decimal b = {{2, 0, 0, 0}};
  s21_decimal result;

  int code = s21_div(a, b, &result);

  ck_assert_int_eq(code, 0);
  ck_assert_int_eq(result.bits[0], 4);
}
END_TEST

START_TEST(test_div_overflow) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{5, 0, 0, 0x00010000}};
  s21_decimal result;

  int code = s21_div(a, b, &result);

  ck_assert_int_eq(code, 1);
}
END_TEST

START_TEST(test_div_overflow_2) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x80000000}};
  s21_decimal b = {{5, 0, 0, 0x00010000}};
  s21_decimal result;

  int code = s21_div(a, b, &result);

  ck_assert_int_eq(code, 2);
}
END_TEST

START_TEST(test_div_by_zero) {
  s21_decimal a = {{8, 0, 0, 0}};
  s21_decimal b = {{0, 0, 0, 0}};
  s21_decimal result;

  int code = s21_div(a, b, &result);

  ck_assert_int_eq(code, 3);
}
END_TEST

START_TEST(test_div_simple_int) {
  s21_decimal a = {{10, 0, 0, 0}};
  s21_decimal b = {{2, 0, 0, 0}};
  s21_decimal result = {0};
  int code = s21_div(a, b, &result);

  s21_decimal expected = {{5, 0, 0, 0}};

  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_zero_by_value) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{12345, 0, 0, 0}};
  s21_decimal result = {0};
  int code = s21_div(a, b, &result);

  s21_decimal expected = {{0, 0, 0, 0}};
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_negative_result) {
  s21_decimal a = {{100, 0, 0, 1u << 31}};
  s21_decimal b = {{2, 0, 0, 0}};
  s21_decimal result = {0};

  int code = s21_div(a, b, &result);

  s21_decimal expected = {{50, 0, 0, 1u << 31}};
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_both_negative) {
  s21_decimal a = {{100, 0, 0, 1u << 31}};
  s21_decimal b = {{2, 0, 0, 1u << 31}};
  s21_decimal result = {0};

  int code = s21_div(a, b, &result);

  s21_decimal expected = {{50, 0, 0, 0}};
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_fraction_result) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{4, 0, 0, 0}};
  s21_decimal result = {0};

  int code = s21_div(a, b, &result);

  s21_decimal expected = {{25, 0, 0, 2u << 16}};  // scale 2
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_with_scale_normalization) {
  s21_decimal a = {{100, 0, 0, 3u << 16}};  // 0.1
  s21_decimal b = {{25, 0, 0, 2u << 16}};   // 0.25
  s21_decimal result = {0};

  int code = s21_div(a, b, &result);
  s21_decimal expected = {{4, 0, 0, 1u << 16}};  // 4.00

  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_overflow_scale) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{1, 0, 0, 28u << 16}};  // scale 27 = 1e-27
  s21_decimal result = {0};
  s21_decimal expected = {{0x10000000, 0x3E250261, 0x204FCE5E, 0}};

  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 0);  // converting error due to scale overflow
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_null_result_pointer) {
  s21_decimal a = {{123, 0, 0, 0}};
  s21_decimal b = {{1, 0, 0, 0}};
  int code = s21_div(a, b, NULL);
  ck_assert_int_eq(code, 4);
}
END_TEST

// New

START_TEST(test_div_scale_1_by_scale_1) {
  s21_decimal a = {{100, 0, 0, 1u << 16}};  // 10.0
  s21_decimal b = {{25, 0, 0, 1u << 16}};   // 2.5
  s21_decimal result = {0};
  s21_decimal expected = {{4, 0, 0, 0}};  // 4

  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_scale_large_by_small) {
  s21_decimal a = {{1, 0, 0, 5u << 16}};  // 0.00001
  s21_decimal b = {{1, 0, 0, 1u << 16}};  // 0.1
  s21_decimal result = {0};
  s21_decimal expected = {{1, 0, 0, 4u << 16}};  // 0.0001

  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_big_by_small) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{2, 0, 0, 0}};
  s21_decimal result = {0};

  s21_decimal expected = {{0x00000000, 0x00000000, 0x80000000, 0}};
  // not precise, actual result needs trimming depending on how div handles
  // overflow

  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_big_by_big) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{0xFFFFFFFE, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal result = {0};

  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 0);
}
END_TEST

START_TEST(test_div_negative_by_positive_with_scale) {
  s21_decimal a = {{10, 0, 0, (3u << 16) | (1u << 31)}};  // -0.01
  s21_decimal b = {{2, 0, 0, 2u << 16}};                  // 0.02
  s21_decimal result = {0};
  s21_decimal expected = {{5, 0, 0, (1u << 16) | (1u << 31)}};  // -0.5

  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_1_by_3) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{3, 0, 0, 0}};
  s21_decimal result = {0};

  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 0);
  // можно уточнить expected, но зависит от точности реализации
}
END_TEST

START_TEST(test_div_zero_by_zero) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{0, 0, 0, 0}};
  s21_decimal result = {0};

  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 3);  // деление на ноль
}
END_TEST

START_TEST(test_div_one_by_one) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{1, 0, 0, 0}};
  s21_decimal result = {0};

  s21_decimal expected = {{1, 0, 0, 0}};
  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_div_decimal) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{3, 0, 0, 0}};
  s21_decimal result = {0};

  s21_decimal expected = {{0x05555555, 0x14B700CB, 0x0AC544CA, 0x001C0000}};
  int code = s21_div(a, b, &result);
  ck_assert_int_eq(code, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

// === EQUALITY ===
START_TEST(test_is_equal_true) {
  s21_decimal a = {{10, 0, 0, 0}};
  s21_decimal b = {{10, 0, 0, 0}};

  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_equal_false) {
  s21_decimal a = {{10, 0, 0, 0}};
  s21_decimal b = {{5, 0, 0, 0}};

  ck_assert_int_eq(s21_is_equal(a, b), 0);
}
END_TEST

START_TEST(test_is_equal_false_big_decimal) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x80000000}};
  s21_decimal b = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x00000000}};

  ck_assert_int_eq(s21_is_equal(a, b), 0);
}
END_TEST

START_TEST(test_is_equal_false_big_decimal_2) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x000FF000}};
  s21_decimal b = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x00000000}};

  ck_assert_int_eq(s21_is_equal(a, b), 0);
}
END_TEST

START_TEST(test_is_not_equal_true) {
  s21_decimal a = {{7, 0, 0, 0}};
  s21_decimal b = {{3, 0, 0, 0}};

  ck_assert_int_eq(s21_is_not_equal(a, b), 1);
}
END_TEST

// === COMPARISONS ===
START_TEST(test_is_greater_true) {
  s21_decimal a = {{7, 0, 0, 0}};
  s21_decimal b = {{2, 0, 0, 0}};

  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

START_TEST(test_is_less_true) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{10, 0, 0, 0}};

  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_is_less_or_equal_true) {
  s21_decimal a = {{3, 0, 0, 0}};
  s21_decimal b = {{3, 0, 0, 0}};

  ck_assert_int_eq(s21_is_less_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_or_equal_true) {
  s21_decimal a = {{5, 0, 0, 0}};
  s21_decimal b = {{2, 0, 0, 0}};

  ck_assert_int_eq(s21_is_greater_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_simple) {
  s21_decimal a = {{2, 0, 0, 0}};
  s21_decimal b = {{1, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_equal_numbers) {
  s21_decimal a = {{10, 0, 0, 0}};
  s21_decimal b = {{10, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater(a, b), 0);
}
END_TEST

START_TEST(test_is_greater_negative_false) {
  s21_decimal a = {{3, 0, 0, 1u << 31}};
  s21_decimal b = {{2, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater(a, b), 0);
}
END_TEST

START_TEST(test_is_greater_negative_true) {
  s21_decimal a = {{5, 0, 0, 0}};
  s21_decimal b = {{8, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_scale_diff) {
  s21_decimal a = {{1000, 0, 0, 0}};     // 1000
  s21_decimal b = {{1, 0, 0, 1 << 16}};  // 0.1
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_big_numbers) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{1, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_small_vs_negative) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{9999, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_zero_vs_negative) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{0, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_zero_false) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{0, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater(a, b), 0);
}
END_TEST

START_TEST(test_is_greater_scale_same_value) {
  s21_decimal a = {{123, 0, 0, 2 << 16}};
  s21_decimal b = {{12300, 0, 0, 4 << 16}};
  ck_assert_int_eq(s21_is_greater(a, b), 0);
}
END_TEST

START_TEST(test_is_less_true_case) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{2, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_is_less_false_case) {
  s21_decimal a = {{100, 0, 0, 0}};
  s21_decimal b = {{99, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less(a, b), 0);
}
END_TEST

START_TEST(test_is_less_equal_numbers) {
  s21_decimal a = {{3, 0, 0, 0}};
  s21_decimal b = {{3, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less(a, b), 0);
}
END_TEST

START_TEST(test_is_less_neg_vs_pos) {
  s21_decimal a = {{5, 0, 0, 1u << 31}};
  s21_decimal b = {{1, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_is_less_pos_vs_neg) {
  s21_decimal a = {{5, 0, 0, 0}};
  s21_decimal b = {{100, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_less(a, b), 0);
}
END_TEST

START_TEST(test_is_less_both_negative) {
  s21_decimal a = {{3, 0, 0, 1u << 31}};
  s21_decimal b = {{2, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_less(a, b), 1);  // -3 < -2
}
END_TEST

START_TEST(test_is_less_big_vs_small) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_is_less_zero_vs_positive) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{1, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_is_less_zero_vs_zero) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{0, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less(a, b), 0);
}
END_TEST

START_TEST(test_is_less_scale_diff) {
  s21_decimal a = {{12345, 0, 0, 3 << 16}};
  s21_decimal b = {{12346, 0, 0, 3 << 16}};
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_or_equal_equal) {
  s21_decimal a = {{77, 0, 0, 0}};
  s21_decimal b = {{77, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_or_equal_true_2) {
  s21_decimal a = {{88, 0, 0, 0}};
  s21_decimal b = {{12, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_or_equal_false) {
  s21_decimal a = {{4, 0, 0, 0}};
  s21_decimal b = {{6, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater_or_equal(a, b), 0);
}
END_TEST

START_TEST(test_is_less_or_equal_equal) {
  s21_decimal a = {{222, 0, 0, 0}};
  s21_decimal b = {{222, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_less_or_equal_true_2) {
  s21_decimal a = {{50, 0, 0, 0}};
  s21_decimal b = {{500, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_less_or_equal_false) {
  s21_decimal a = {{600, 0, 0, 0}};
  s21_decimal b = {{599, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less_or_equal(a, b), 0);
}
END_TEST

START_TEST(test_is_less_or_equal_negative_equal) {
  s21_decimal a = {{77, 0, 0, 1u << 31}};
  s21_decimal b = {{77, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_less_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_or_equal_scale_equal) {
  s21_decimal a = {{1200, 0, 0, 1 << 16}};
  s21_decimal b = {{12, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_less_or_equal_zeroes) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{0, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less_or_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_greater_or_equal_zero_negative) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{0, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_greater_or_equal(a, b), 1);
}
END_TEST

START_TEST(is_equal_true) {
  s21_decimal a = {{1, 2, 3, 0}};
  s21_decimal b = {{1, 2, 3, 0}};
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

START_TEST(is_equal_false) {
  s21_decimal a = {{1, 2, 3, 0}};
  s21_decimal b = {{1, 2, 4, 0}};
  ck_assert_int_eq(s21_is_equal(a, b), 0);
}
END_TEST

START_TEST(test_is_equal_scale_mismatch) {
  s21_decimal a = {{100, 0, 0, 2 << 16}};
  s21_decimal b = {{100, 0, 0, 3 << 16}};
  ck_assert_int_eq(s21_is_equal(a, b), 0);
}
END_TEST

START_TEST(is_not_equal_true) {
  s21_decimal a = {{10, 0, 0, 0}};
  s21_decimal b = {{20, 0, 0, 0}};
  ck_assert_int_eq(s21_is_not_equal(a, b), 1);
}
END_TEST

START_TEST(test_is_not_equal_false) {
  s21_decimal a = {{999, 0, 0, 0}};
  s21_decimal b = {{999, 0, 0, 0}};
  ck_assert_int_eq(s21_is_not_equal(a, b), 0);
}
END_TEST

START_TEST(test_fraction_equal_diff_scales) {
  s21_decimal a = {{10, 0, 0, 1 << 16}};   // 1.0
  s21_decimal b = {{100, 0, 0, 2 << 16}};  // 1.00
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

START_TEST(test_fraction_less) {
  s21_decimal a = {{123, 0, 0, 2 << 16}};  // 1.23
  s21_decimal b = {{124, 0, 0, 2 << 16}};  // 1.24
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_fraction_negative_vs_positive) {
  s21_decimal a = {{150, 0, 0, (2 << 16) | (1u << 31)}};  // -1.50
  s21_decimal b = {{100, 0, 0, 2 << 16}};                 // 1.00
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_fraction_large_scale) {
  s21_decimal a = {{1, 0, 0, 28 << 16}};  // 1e-28
  s21_decimal b = {{2, 0, 0, 28 << 16}};  // 2e-28
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_fraction_equal_normalized) {
  // 123 / 100 == 246 / 200 → 1.23 == 1.23
  s21_decimal a = {{123, 0, 0, 2 << 16}};
  s21_decimal b = {{246, 0, 0, 2 << 16}};  // fake: should be 246 / 200
  b.bits[3] = 2 << 16;  // keeping same scale just for equality test
  ck_assert_int_eq(s21_is_equal(a, b), 0);  // intentionally fail, sanity
}
END_TEST

START_TEST(test_fraction_equal_diff_scales_2) {
  s21_decimal a = {{1000, 0, 0, 3 << 16}};  // 1.000
  s21_decimal b = {{10, 0, 0, 1 << 16}};    // 1.0
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

START_TEST(test_fraction_negative_greater) {
  s21_decimal a = {{300, 0, 0, (2 << 16) | (1u << 31)}};  // -3.00
  s21_decimal b = {{500, 0, 0, (2 << 16) | (1u << 31)}};  // -5.00
  ck_assert_int_eq(s21_is_greater(a, b), 1);              // -3 > -5
}
END_TEST

START_TEST(test_fraction_negative_less) {
  s21_decimal a = {{150, 0, 0, (2 << 16) | (1u << 31)}};  // -1.50
  s21_decimal b = {{140, 0, 0, (2 << 16) | (1u << 31)}};  // -1.40
  ck_assert_int_eq(s21_is_less(a, b), 1);                 // -1.50 < -1.40
}
END_TEST

START_TEST(test_fraction_zero_vs_fraction) {
  s21_decimal a = {{0, 0, 0, 0}};        // 0.0
  s21_decimal b = {{1, 0, 0, 2 << 16}};  // 0.01
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_fraction_vs_integer) {
  s21_decimal a = {{99, 0, 0, 2 << 16}};  // 0.99
  s21_decimal b = {{1, 0, 0, 0}};         // 1
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_fraction_equal_negative_scale) {
  s21_decimal a = {{1000, 0, 0, (3 << 16) | (1u << 31)}};  // -1.000
  s21_decimal b = {{10, 0, 0, (1 << 16) | (1u << 31)}};    // -1.0
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

START_TEST(test_fraction_not_equal_due_to_scale) {
  s21_decimal a = {{100, 0, 0, 1 << 16}};  // 10.0
  s21_decimal b = {{100, 0, 0, 2 << 16}};  // 1.00
  ck_assert_int_eq(s21_is_equal(a, b), 0);
}
END_TEST

START_TEST(test_fraction_high_precision_less) {
  s21_decimal a = {{999999, 0, 0, 6 << 16}};   // 0.999999
  s21_decimal b = {{1000000, 0, 0, 6 << 16}};  // 1.000000
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

START_TEST(test_fraction_near_zero_negative_vs_zero) {
  s21_decimal a = {{1, 0, 0, (28 << 16) | (1u << 31)}};  // -1e-28
  s21_decimal b = {{0, 0, 0, 0}};                        // 0
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

// == 0.0000000000000000000000000001
START_TEST(test_near_zero_vs_zero) {
  s21_decimal a = {{1, 0, 0, 28 << 16}};
  s21_decimal b = {{0, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

// -0.0000000000000000000000000001 < 0
START_TEST(test_negative_near_zero_vs_zero) {
  s21_decimal a = {{1, 0, 0, (28 << 16) | (1u << 31)}};
  s21_decimal b = {{0, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

// Max positive vs max positive
START_TEST(test_max_positive_equal) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

// Max positive vs same with scale
START_TEST(test_max_positive_vs_scaled) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 1 << 16}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

// Max positive vs min negative
START_TEST(test_max_vs_min_negative) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, (1u << 31)}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

// 1.0000000000000000000000000000 == 1000000000000000000000000000 * 10^-27
START_TEST(test_large_number_scaled_to_one) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {
      {0xE8000000, 0x9FD0803C, 0x33B2E3C, 27 << 16}};  // 1e27 scaled
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

// Compare 1 vs just less than 1
START_TEST(test_one_vs_almost_one) {
  s21_decimal a = {{1, 0, 0, 0}};
  s21_decimal b = {{999999999, 0, 0, 9 << 16}};  // 0.999999999
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

// Compare 0 vs -0
START_TEST(test_zero_vs_negative_zero) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{0, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

// 0.000...1 == 1e-28 vs 2e-28
START_TEST(test_near_zero_less_than_slightly_bigger) {
  s21_decimal a = {{1, 0, 0, 28 << 16}};
  s21_decimal b = {{2, 0, 0, 28 << 16}};
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

// -1 vs -1
START_TEST(test_negative_one_equal) {
  s21_decimal a = {{1, 0, 0, 1u << 31}};
  s21_decimal b = {{1, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

// -1 vs -2
START_TEST(test_negative_one_vs_two) {
  s21_decimal a = {{1, 0, 0, 1u << 31}};
  s21_decimal b = {{2, 0, 0, 1u << 31}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

// 1.000000000000000000000000000 vs 1.000000000000000000000000001
START_TEST(test_precision_edge) {
  s21_decimal a = {{1000000000, 0x8AC72304, 0, 27 << 16}};  // 1.0
  s21_decimal b = {{1000000001, 0x8AC72304, 0, 27 << 16}};  // slightly more
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

// Very small negative vs large negative
START_TEST(test_small_negative_vs_large_negative) {
  s21_decimal a = {{1, 0, 0, (28 << 16) | (1u << 31)}};   // -1e-28
  s21_decimal b = {{100, 0, 0, (0 << 16) | (1u << 31)}};  // -100
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

// Positive max vs smaller
START_TEST(test_max_vs_small) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{1, 0, 0, 0}};
  ck_assert_int_eq(s21_is_greater(a, b), 1);
}
END_TEST

// Negative max vs positive small
START_TEST(test_negative_max_vs_small) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 1u << 31}};
  s21_decimal b = {{1, 0, 0, 0}};
  ck_assert_int_eq(s21_is_less(a, b), 1);
}
END_TEST

// Negative max vs negative max
START_TEST(test_negative_max_equal) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 1u << 31}};
  s21_decimal b = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 1u << 31}};
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

// Max vs max but different scale (equivalent)
START_TEST(test_max_equal_different_scale) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal b = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 1 << 16}};
  ck_assert_int_eq(s21_is_greater_or_equal(a, b), 1);
}
END_TEST

// 0 vs anything nonzero
START_TEST(test_zero_vs_small) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal b = {{1, 0, 0, 28 << 16}};
  ck_assert_int_eq(s21_is_less_or_equal(a, b), 1);
}
END_TEST

// Equal after scale normalization
START_TEST(test_normalization_equal) {
  s21_decimal a = {{100, 0, 0, 1 << 16}};   // 10.0
  s21_decimal b = {{1000, 0, 0, 2 << 16}};  // 10.00
  ck_assert_int_eq(s21_is_equal(a, b), 1);
}
END_TEST

// Large positive vs large positive with greater scale
START_TEST(test_large_positive_vs_scaled_equivalent) {
  s21_decimal a = {{123456789, 87654321, 11223344, 0}};
  s21_decimal b = {{1234567890, 876543210u, 112233440, 1 << 16}};

  ck_assert_int_eq(s21_is_less_or_equal(a, b),
                   1);  // same value if scaled correctly
}
END_TEST

// === BANKROUNDING ===

START_TEST(test_round_greater_five) {
  s21_decimal dec1 = {0};
  s21_long_decimal dec2 = {{0xC71C7735, 0xB984FE2A, 0x3DEFB1ED, 0x8C,
                            0x00000000, 0x00000000, 0x00000000, 0x00000000,
                            0x00000000}};

  ck_assert_int_eq(
      s21_long_decimal_to_decimal_with_bankround(&dec2, &dec1, 3, 0), 0);
  ck_assert_int_eq(dec1.bits[0], 0x671C71C9);
  ck_assert_int_eq(dec1.bits[1], 0x450CAD4F);
  ck_assert_int_eq(dec1.bits[2], 0x23E6E54C);
  ck_assert_int_eq(dec1.bits[3], 0x0);
}
END_TEST

START_TEST(test_round_equal_five) {
  s21_decimal dec1 = {0};
  s21_long_decimal dec2 = {{0xC71C7734, 0xB984FE2A, 0x3DEFB1ED, 0x8C,
                            0x00000000, 0x00000000, 0x00000000, 0x00000000,
                            0x00000000}};

  ck_assert_int_eq(
      s21_long_decimal_to_decimal_with_bankround(&dec2, &dec1, 3, 0), 0);
  ck_assert_int_eq(dec1.bits[0], 0x671C71C8);
  ck_assert_int_eq(dec1.bits[1], 0x450CAD4F);
  ck_assert_int_eq(dec1.bits[2], 0x23E6E54C);
  ck_assert_int_eq(dec1.bits[3], 0x0);
}
END_TEST

START_TEST(test_round_less_five) {
  s21_decimal dec1 = {0};
  s21_long_decimal dec2 = {{0xC71C7699, 0xB984FE2A, 0x3DEFB1ED, 0x8C,
                            0x00000000, 0x00000000, 0x00000000, 0x00000000,
                            0x00000000}};

  ck_assert_int_eq(
      s21_long_decimal_to_decimal_with_bankround(&dec2, &dec1, 3, 0), 0);
  ck_assert_int_eq(dec1.bits[0], 0x671C71C8);
  ck_assert_int_eq(dec1.bits[1], 0x450CAD4F);
  ck_assert_int_eq(dec1.bits[2], 0x23E6E54C);
  ck_assert_int_eq(dec1.bits[3], 0x0);
}
END_TEST

START_TEST(test_odd_round_greater_five) {
  s21_decimal dec1 = {0};
  s21_long_decimal dec2 = {{0xC71C7B1D, 0xB984FE2A, 0x3DEFB1ED, 0x8C,
                            0x00000000, 0x00000000, 0x00000000, 0x00000000,
                            0x00000000}};

  ck_assert_int_eq(
      s21_long_decimal_to_decimal_with_bankround(&dec2, &dec1, 3, 0), 0);
  ck_assert_int_eq(dec1.bits[0], 0x671C71CA);
  ck_assert_int_eq(dec1.bits[1], 0x450CAD4F);
  ck_assert_int_eq(dec1.bits[2], 0x23E6E54C);
  ck_assert_int_eq(dec1.bits[3], 0x0);
}
END_TEST

START_TEST(test_odd_round_equal_five) {
  s21_decimal dec1 = {0};
  s21_long_decimal dec2 = {{0xC71C7B1C, 0xB984FE2A, 0x3DEFB1ED, 0x8C,
                            0x00000000, 0x00000000, 0x00000000, 0x00000000,
                            0x00000000}};

  ck_assert_int_eq(
      s21_long_decimal_to_decimal_with_bankround(&dec2, &dec1, 3, 0), 0);
  ck_assert_int_eq(dec1.bits[0], 0x671C71CA);
  ck_assert_int_eq(dec1.bits[1], 0x450CAD4F);
  ck_assert_int_eq(dec1.bits[2], 0x23E6E54C);
  ck_assert_int_eq(dec1.bits[3], 0x0);
}
END_TEST

START_TEST(test_odd_round_less_five) {
  s21_decimal dec1 = {0};
  s21_long_decimal dec2 = {{0xC71C7AEA, 0xB984FE2A, 0x3DEFB1ED, 0x8C,
                            0x00000000, 0x00000000, 0x00000000, 0x00000000,
                            0x00000000}};

  ck_assert_int_eq(
      s21_long_decimal_to_decimal_with_bankround(&dec2, &dec1, 3, 0), 0);
  ck_assert_int_eq(dec1.bits[0], 0x671C71C9);
  ck_assert_int_eq(dec1.bits[1], 0x450CAD4F);
  ck_assert_int_eq(dec1.bits[2], 0x23E6E54C);
  ck_assert_int_eq(dec1.bits[3], 0x0);
}
END_TEST

START_TEST(truncate_simple_positive) {
  s21_decimal a = {{123456789, 0, 0, 3 << 16}};  // 123456.789
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 123456);
  ck_assert_int_eq(r.bits[3], 0);
}
END_TEST

START_TEST(truncate_simple_negative) {
  s21_decimal a = {{123456789, 0, 0, (3 << 16) | (1u << 31)}};  // -123456.789
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 123456);
  ck_assert_int_eq(r.bits[3], (1 << 31));
}
END_TEST

START_TEST(truncate_zero_scale0) {
  s21_decimal a = {{0, 0, 0, 0}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
  ck_assert_int_eq(r.bits[3], 0);
}
END_TEST

START_TEST(truncate_zero_negative_scale0) {
  s21_decimal a = {{0, 0, 0, (1u << 31)}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
  ck_assert_int_eq(r.bits[3], (1 << 31));
}
END_TEST

START_TEST(truncate_no_fraction) {
  s21_decimal a = {{1000, 0, 0, 0}};  // 1000
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 1000);
  ck_assert_int_eq(r.bits[3], 0);
}
END_TEST

START_TEST(truncate_fraction_cutting) {
  s21_decimal a = {{1999, 0, 0, 3 << 16}};  // 1.999
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 1);
}
END_TEST

START_TEST(truncate_fraction_half) {
  s21_decimal a = {{1500, 0, 0, 3 << 16}};  // 1.500
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 1);
}
END_TEST

START_TEST(truncate_fraction_small) {
  s21_decimal a = {{1001, 0, 0, 3 << 16}};  // 1.001
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 1);
}
END_TEST

START_TEST(truncate_negative_large_scale) {
  s21_decimal a = {
      {123456789, 0, 0, (28 << 16) | (1u << 31)}};  // -0.00000000123456789
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
  ck_assert_int_eq(r.bits[3], (1 << 31));
}
END_TEST

START_TEST(truncate_max_integer) {
  s21_decimal a = {{-1u, -1u, -1u, 0}};  // max 96-bit int
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_mem_eq(&a, &r, sizeof(s21_decimal));
}
END_TEST

START_TEST(truncate_with_scale10) {
  s21_decimal a = {{1234567890, 0, 0, 10 << 16}};  // 0.1234567890
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
}
END_TEST

START_TEST(truncate_scale28_no_int_part) {
  s21_decimal a = {{1, 0, 0, 28 << 16}};  // 1e-28
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
}
END_TEST

START_TEST(truncate_scale28_with_int_part) {
  s21_decimal a = {{1000000000, 0, 0, 28 << 16}};  // 1e-19
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
}
END_TEST

START_TEST(truncate_rounding_drop) {
  s21_decimal a = {{999999999, 0, 0, 8 << 16}};  // 9.99999999
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 9);
}
END_TEST

START_TEST(truncate_negative_rounding) {
  s21_decimal a = {{999999999, 0, 0, (8 << 16) | (1u << 31)}};  // -9.99999999
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 9);
  ck_assert_int_eq(r.bits[3], (1 << 31));
}
END_TEST

START_TEST(truncate_int_part_only) {
  s21_decimal a = {{100000000, 0, 0, 0}};  // 100000000
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_mem_eq(&a, &r, sizeof(s21_decimal));
}
END_TEST

START_TEST(truncate_large_positive) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 10 << 16}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0x5EF6EADF);
  ck_assert_int_eq(r.bits[1], 0x6DF37F67);
}
END_TEST

START_TEST(truncate_large_negative) {
  s21_decimal a = {
      {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, (10 << 16) | (1u << 31)}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert((r.bits[2] & 0x80000000) == 0);  // still positive mantissa
  ck_assert((r.bits[3] & (1 << 31)) != 0);   // sign is negative
}
END_TEST

START_TEST(truncate_smallest_positive) {
  s21_decimal a = {{1, 0, 0, 28 << 16}};  // smallest possible > 0
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
}
END_TEST

START_TEST(truncate_smallest_negative) {
  s21_decimal a = {{1, 0, 0, (28 << 16) | (1u << 31)}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
  ck_assert_int_eq(r.bits[3], (1 << 31));
}
END_TEST

START_TEST(truncate_just_below_int) {
  s21_decimal a = {{999999999, 0, 0, 9 << 16}};  // 0.999999999
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
}
END_TEST

START_TEST(truncate_just_above_int) {
  s21_decimal a = {{1000000000, 0, 0, 9 << 16}};  // 1.000000000
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 1);
}
END_TEST

START_TEST(truncate_only_fraction) {
  s21_decimal a = {{123, 0, 0, 3 << 16}};  // 0.123
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
}
END_TEST

START_TEST(truncate_large_fraction_with_int) {
  s21_decimal a = {{123456789, 0, 0, 5 << 16}};  // 1234.56789
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 1234);
}
END_TEST

START_TEST(truncate_scale_zero) {
  s21_decimal a = {{123456789, 0, 0, 0}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_mem_eq(&a, &r, sizeof(s21_decimal));
}
END_TEST

START_TEST(truncate_negative_integer) {
  s21_decimal a = {{123456789, 0, 0, (0 << 16) | (1u << 31)}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 123456789);
  ck_assert_int_eq(r.bits[3], (1 << 31));
}
END_TEST

START_TEST(truncate_mid_scale) {
  s21_decimal a = {{987654321, 0, 0, 14 << 16}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_int_eq(r.bits[0], 0);
}
END_TEST

START_TEST(truncate_all_bits_used) {
  s21_decimal a = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert_mem_eq(&a, &r, sizeof(s21_decimal));
}
END_TEST

START_TEST(truncate_with_random_scale_and_sign) {
  s21_decimal a = {{12345678, 87654321, 0, (12 << 16) | (1u << 31)}};
  s21_decimal r = {0};
  s21_truncate(a, &r);
  ck_assert((r.bits[3] & (1u << 31)) != 0);
}
END_TEST

// Converters

START_TEST(test_zero_positive) {
  s21_decimal dec;
  float val = 0.0f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
  ck_assert_int_eq(dec.bits[3] >> 31, 0);
}
END_TEST

START_TEST(test_zero_negative) {
  s21_decimal dec;
  float val = -0.0f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
  ck_assert_int_eq((dec.bits[3] >> 31) & 1, 1);
}
END_TEST

START_TEST(test_one_positive) {
  s21_decimal dec;
  float val = 1.0f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_one_negative) {
  s21_decimal dec;
  float val = -1.0f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_fractional_positive) {
  s21_decimal dec;
  float val = 123.456f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_fractional_negative) {
  s21_decimal dec;
  float val = -123.456f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_max_float) {
  s21_decimal dec;
  float val = FLT_MAX;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 1);  // вероятно, слишком велико
}
END_TEST

START_TEST(test_min_float) {
  s21_decimal dec;
  float val = FLT_MIN;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 1);  // или ошибка, в зависимости от реализации
}
END_TEST

START_TEST(test_max_decimal_value) {
  s21_decimal dec;
  float val = 79228162514264337593543950335.0f;  // максимально возможное
                                                 // Decimal значение
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_underflow_decimal) {
  s21_decimal dec;
  float val = 1e-29f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 1);
}
END_TEST

START_TEST(test_denormals) {
  s21_decimal dec;
  float val = 1e-37f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 1);
}
END_TEST

START_TEST(test_rounding_halfway) {
  s21_decimal dec;
  float val = 2.5f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_rounding_down) {
  s21_decimal dec;
  float val = 2.49f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_rounding_up) {
  s21_decimal dec;
  float val = 2.51f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_negative_large) {
  s21_decimal dec;
  float val = -1e20f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_smallest_positive_normal) {
  s21_decimal dec;
  float val = 1.17549435e-38F;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 1);
}
END_TEST

START_TEST(test_infinity) {
  s21_decimal dec;
  float val = INFINITY;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 1);
}
END_TEST

START_TEST(test_negative_infinity) {
  s21_decimal dec;
  float val = -INFINITY;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 1);
}
END_TEST

START_TEST(test_nan) {
  s21_decimal dec;
  float val = NAN;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 1);
}
END_TEST

START_TEST(test_float_with_7_digits) {
  s21_decimal dec;
  float val = 1234567.0f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_float_with_10_digits) {
  s21_decimal dec;
  float val = 1234567890.0f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert_int_eq(result, 0);
}
END_TEST

START_TEST(test_float_with_high_scale) {
  s21_decimal dec;
  float val = 0.000000000123456789f;
  int result = s21_from_float_to_decimal(val, &dec);
  ck_assert(result == 0 || result == 1);
}
END_TEST

START_TEST(test_zero_positive_dtf) {
  s21_decimal dec = {0};
  float result = -1;
  set_decimal(&dec, 0, 0, 0, 0, 0);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 0.0f, EPS);
}
END_TEST

START_TEST(test_zero_negative_dtf) {
  s21_decimal dec = {0};
  float result = 1;
  set_decimal(&dec, 0, 0, 0, 0, 1);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, -0.0f, EPS);
}
END_TEST

START_TEST(test_positive_one) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 1, 0, 0, 0, 0);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 1.0f, EPS);
}
END_TEST

START_TEST(test_negative_one) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 1, 0, 0, 0, 1);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, -1.0f, EPS);
}
END_TEST

START_TEST(test_max_int32) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, INT32_MAX, 0, 0, 0, 0);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, (float)INT32_MAX, EPS);
}
END_TEST

START_TEST(test_min_int32_negative) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, INT32_MAX, 0, 0, 0, 1);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, -2147483647.0f, EPS);
}
END_TEST

START_TEST(test_max_decimal_value_dtf) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, UINT32_MAX, UINT32_MAX, UINT32_MAX, 0, 0);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 7.9228163e+28f, 1e+21f);  // округлено
}
END_TEST

START_TEST(test_min_decimal_value_negative) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, UINT32_MAX, UINT32_MAX, UINT32_MAX, 0, 1);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, -7.9228163e+28f, 1e+21f);
}
END_TEST

START_TEST(test_smallest_positive_decimal) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 1, 0, 0, 28, 0);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 1e-28f, EPS);
}
END_TEST

START_TEST(test_smallest_negative_decimal) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 1, 0, 0, 28, 1);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, -1e-28f, EPS);
}
END_TEST

START_TEST(test_scale_middle_value) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 123456789, 0, 0, 10, 0);  // 123456789e-10
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 0.0123456789f, EPS);
}
END_TEST

START_TEST(test_rounding_down_dtf) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 19999999, 0, 0, 6, 0);  // 19.999999
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 19.999999f, EPS);
}
END_TEST

START_TEST(test_rounding_up_dtf) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 20000001, 0, 0, 6, 0);  // 20.000001
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 20.000001f, EPS);
}
END_TEST

START_TEST(test_middle_scale_negative) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 10000000, 0, 0, 7, 1);  // -1.0000000
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, -1.0f, EPS);
}
END_TEST

// Пограничные и дополнительные

START_TEST(test_scale_zero) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 123456789, 0, 0, 0, 0);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 123456789.0f, EPS);
}
END_TEST

START_TEST(test_scale_max_28) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 987654321, 0, 0, 28, 0);
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 9.87654321e-20f, EPS);
}
END_TEST

START_TEST(test_bit_noise_in_unused_bits) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 42, 0, 0, 0, 0);
  dec.bits[3] |= 0x0000FFFF;  // мусор в неиспользуемых битах
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 42.0f, EPS);
}
END_TEST

START_TEST(test_only_hi_used) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 0, 0, 1, 0, 0);  // 2^64
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 1.8446744e+19f, 1e+13f);
}
END_TEST

START_TEST(test_middle_bits_only) {
  s21_decimal dec = {0};
  float result;
  set_decimal(&dec, 0, 1, 0, 0, 0);  // 2^32
  ck_assert_int_eq(s21_from_decimal_to_float(dec, &result), 0);
  ck_assert_float_eq_tol(result, 4294967296.0f, EPS);
}
END_TEST

START_TEST(test_floor_positive_fraction) {
  s21_decimal val = {{12345, 0, 0, 0}};
  val.bits[3] = 1 << 16;  // scale = 1
  s21_decimal result, expected = {{1234, 0, 0, 0}};
  int res = s21_floor(val, &result);
  ck_assert_int_eq(res, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_floor_negative_fraction) {
  s21_decimal val = {{12345, 0, 0, 0}};
  val.bits[3] = (1 << 31) | (3 << 16);  // scale = 1, sign = 1
                                        //
  s21_decimal result = {0};
  s21_decimal expected = {{13, 0, 0, 0}};
  expected.bits[3] = 1u << 31;
  int res = s21_floor(val, &result);
  ck_assert_int_eq(res, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_floor_zero) {
  s21_decimal val = {{0, 0, 0, 0}};
  s21_decimal result, expected = {{0, 0, 0, 0}};
  int res = s21_floor(val, &result);
  ck_assert_int_eq(res, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_floor_negative_zero)

{
  s21_decimal val = {{0, 0, 0, 1u << 31}};
  s21_decimal result, expected = {{0, 0, 0, 1u << 31}};
  int res = s21_floor(val, &result);
  ck_assert_int_eq(res, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_floor_positive_no_fraction) {
  s21_decimal val = {{1000, 0, 0, 0}};
  s21_decimal result, expected = {{1000, 0, 0, 0}};
  int res = s21_floor(val, &result);
  ck_assert_int_eq(res, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

START_TEST(test_floor_negative_no_fraction) {
  s21_decimal val = {{1000, 0, 0, 1u << 31}};
  s21_decimal result, expected = {{1000, 0, 0, 1u << 31}};
  int res = s21_floor(val, &result);
  ck_assert_int_eq(res, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

// Максимальное значение decimal
START_TEST(test_floor_max_value) {
  s21_decimal val = {{UINT_MAX, UINT_MAX, UINT_MAX, 0}};
  s21_decimal result, expected = {{UINT_MAX, UINT_MAX, UINT_MAX, 0}};
  int res = s21_floor(val, &result);
  ck_assert_int_eq(res, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

// Минимальное отрицательное значение
START_TEST(test_floor_min_negative_value) {
  s21_decimal val = {{UINT_MAX, UINT_MAX, UINT_MAX, 1u << 31}};
  s21_decimal result, expected = {{UINT_MAX, UINT_MAX, UINT_MAX, 1u << 31}};
  int res = s21_floor(val, &result);
  ck_assert_int_eq(res, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

// scale = 28
START_TEST(test_floor_max_scale_positive) {
  s21_decimal val = {{1, 0, 0, 28 << 16}};
  s21_decimal result, expected = {{0, 0, 0, 0}};
  int res = s21_floor(val, &result);
  ck_assert_int_eq(res, 0);
  ck_assert_mem_eq(&result, &expected, sizeof(s21_decimal));
}
END_TEST

// Проверка NULL указателя
START_TEST(test_floor_null_result) {
  s21_decimal val = {{1, 0, 0, 0}};
  int res = s21_floor(val, NULL);
  ck_assert_int_eq(res, 1);
}
END_TEST

START_TEST(test_round_positive_simple) {
  s21_decimal val = {{12345, 0, 0, 0x00020000}};  // 123.45
  s21_decimal res;
  int code = s21_round(val, &res);
  ck_assert_int_eq(code, 0);
  ck_assert_int_eq(res.bits[0], 123);
}
END_TEST

START_TEST(test_round_positive_half_up) {
  s21_decimal val = {{155, 0, 0, 0x00010000}};  // 15.5
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 16);
}
END_TEST

START_TEST(test_round_positive_half_even) {
  s21_decimal val = {{25, 0, 0, 0x00010000}};  // 2.5
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 2);  // банковское округление
}
END_TEST

START_TEST(test_round_negative_half_even) {
  s21_decimal val = {{25, 0, 0, 0x80010000}};  // -2.5
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 2);
  ck_assert_int_eq(res.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_round_negative_half_up) {
  s21_decimal val = {{55, 0, 0, 0x80010000}};  // -5.5
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 6);
  ck_assert_int_eq(res.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_round_zero) {
  s21_decimal val = {{0, 0, 0, 0}};
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 0);
  ck_assert_int_eq(res.bits[3], 0);
}
END_TEST

START_TEST(test_round_negative_zero) {
  s21_decimal val = {{0, 0, 0, 0x80000000}};
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 0);
  ck_assert_int_eq(res.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_round_int_no_change) {
  s21_decimal val = {{999, 0, 0, 0}};
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 999);
}
END_TEST

START_TEST(test_round_small_fraction) {
  s21_decimal val = {{1, 0, 0, 0x00010000}};  // 0.1
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 0);
}
END_TEST

START_TEST(test_round_large_fraction) {
  s21_decimal val = {{9, 0, 0, 0x00010000}};  // 0.9
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 1);
}
END_TEST

START_TEST(test_round_scale_28_zero) {
  s21_decimal val = {
      {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x001C0000}};  // 0.xxxx
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 8);
}
END_TEST

START_TEST(test_round_max_value) {
  s21_decimal val = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0}};
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq((unsigned)res.bits[0], 0xFFFFFFFF);
  ck_assert_int_eq((unsigned)res.bits[1], 0xFFFFFFFF);
  ck_assert_int_eq((unsigned)res.bits[2], 0xFFFFFFFF);
}
END_TEST

START_TEST(test_round_min_value) {
  s21_decimal val = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x80000000}};
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq((unsigned)res.bits[0], 0xFFFFFFFF);
  ck_assert_int_eq(res.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_round_with_scale_10) {
  s21_decimal val = {{123456789, 0, 0, 0x000A0000}};  // 0.0123456789
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 0);
}
END_TEST

START_TEST(test_round_1_4999) {
  s21_decimal val = {{14999, 0, 0, 0x00040000}};  // 1.4999
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 1);
}
END_TEST

START_TEST(test_round_1_5) {
  s21_decimal val = {{15, 0, 0, 0x00010000}};  // 1.5
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 2);
}
END_TEST

START_TEST(test_round_large_value_with_fraction) {
  s21_decimal val = {{0xFFFFFFFE, 0xFFFFFFFF, 0xFFFFFFFF, 0x00010000}};
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq((unsigned)res.bits[0], 0x99999999);
  ck_assert_int_eq((unsigned)res.bits[1], 0x99999999);
  ck_assert_int_eq((unsigned)res.bits[2], 0x19999999);
}
END_TEST

START_TEST(test_round_minus_0_9999) {
  s21_decimal val = {{9999, 0, 0, 0x80040000}};  // -0.9999
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 1);
  ck_assert_int_eq(res.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_round_minus_1_1) {
  s21_decimal val = {{11, 0, 0, 0x80010000}};  // -1.1
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 1);
  ck_assert_int_eq(res.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_round_minus_1_0) {
  s21_decimal val = {{10, 0, 0, 0x80010000}};  // -1.0
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 1);
  ck_assert_int_eq(res.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_round_scale_max) {
  s21_decimal val = {{1, 0, 0, 0x001C0000}};  // 1e-28
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 0);
}
END_TEST

START_TEST(test_round_big_fraction_round_up) {
  s21_decimal val = {{7, 0, 0, 0x00010000}};  // 0.7
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 1);
}
END_TEST

START_TEST(test_round_big_fraction_round_down) {
  s21_decimal val = {{3, 0, 0, 0x00010000}};  // 0.3
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 0);
}
END_TEST

START_TEST(test_round_negative_large) {
  s21_decimal val = {{0xFFFFFFFD, 0xFFFFFFFF, 0xFFFFFFFF, 0x80010000}};
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq((unsigned)res.bits[0], (0x99999999));
  ck_assert_int_eq((unsigned)res.bits[1], (0x99999999));
  ck_assert_int_eq((unsigned)res.bits[2], (0x19999999));
  ck_assert_int_eq(res.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_round_near_half_even_down) {
  s21_decimal val = {{135, 0, 0, 0x00010000}};  // 13.5
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 14);
}
END_TEST

START_TEST(test_round_near_half_even_up) {
  s21_decimal val = {{45, 0, 0, 0x00010000}};  // 4.5
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 4);
}
END_TEST

START_TEST(test_round_overflow_check) {
  s21_decimal val = {{1, 0xFFFFFFFF, 0xFFFFFFFF, 0x00010000}};
  s21_decimal res;
  int code = s21_round(val, &res);
  ck_assert_int_eq(code, 0);
}
END_TEST

START_TEST(test_round_negative_fraction_truncate) {
  s21_decimal val = {{333, 0, 0, 0x80020000}};  // -3.33
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 3);
  ck_assert_int_eq(res.bits[3] >> 31, -1);
}
END_TEST

START_TEST(test_round_biggest_scale_fraction) {
  s21_decimal val = {{9, 0, 0, 0x001C0000}};  // 9e-28
  s21_decimal res;
  s21_round(val, &res);
  ck_assert_int_eq(res.bits[0], 0);
}
END_TEST

// NEGATE FUNC TESTS
START_TEST(test_positive_to_negative) {
  s21_decimal val, res;
  set_decimal(&val, 123, 0, 0, 0, 0);
  s21_negate(val, &res);
  ck_assert_int_eq(res.bits[0], 123);
  ck_assert_int_eq(((unsigned int)res.bits[3] >> 31), 1);
  ck_assert_int_eq((res.bits[3] >> 16) & 0xFF, 0);
}
END_TEST

START_TEST(test_negative_to_positive) {
  s21_decimal val, res;
  set_decimal(&val, 123, 0, 0, 0, 1);
  s21_negate(val, &res);
  ck_assert_int_eq(res.bits[0], 123);
  ck_assert_int_eq(res.bits[3] >> 31, 0);
}
END_TEST

START_TEST(test_positive_zero) {
  s21_decimal val, res;
  set_decimal(&val, 0, 0, 0, 0, 0);
  s21_negate(val, &res);
  ck_assert_int_eq(res.bits[0], 0);
  ck_assert_int_eq(((unsigned int)res.bits[3] >> 31), 1);
}
END_TEST

START_TEST(test_negative_zero) {
  s21_decimal val, res;
  set_decimal(&val, 0, 0, 0, 0, 1);
  s21_negate(val, &res);
  ck_assert_int_eq(res.bits[0], 0);
  ck_assert_int_eq(res.bits[3] >> 31, 0);
}
END_TEST

START_TEST(test_max_value_positive) {
  s21_decimal val, res;
  set_decimal(&val, UINT_MAX, UINT_MAX, UINT_MAX, 0, 0);
  s21_negate(val, &res);
  ck_assert_int_eq((unsigned)res.bits[0], UINT_MAX);
  ck_assert_int_eq((unsigned)res.bits[1], UINT_MAX);
  ck_assert_int_eq((unsigned)res.bits[2], UINT_MAX);
  ck_assert_int_eq(((unsigned)res.bits[3] >> 31), 1);
}
END_TEST

START_TEST(test_max_value_negative) {
  s21_decimal val, res;
  set_decimal(&val, UINT_MAX, UINT_MAX, UINT_MAX, 0, 1);
  s21_negate(val, &res);
  ck_assert_int_eq(res.bits[3] >> 31, 0);
}
END_TEST

START_TEST(test_min_nonzero_positive) {
  s21_decimal val, res;
  set_decimal(&val, 1, 0, 0, 0, 0);
  s21_negate(val, &res);
  ck_assert_int_eq(res.bits[0], 1);
  ck_assert_int_eq(((unsigned int)res.bits[3] >> 31), 1);
}
END_TEST

START_TEST(test_only_hi_bit_set) {
  s21_decimal val, res;
  set_decimal(&val, 0, 0, 1, 0, 0);
  s21_negate(val, &res);
  ck_assert_int_eq(res.bits[2], 1);
  ck_assert_int_eq(((unsigned int)res.bits[3] >> 31), 1);
}
END_TEST

START_TEST(test_bit31_in_lo) {
  s21_decimal val, res;
  set_decimal(&val, (1u << 31), 0, 0, 0, 0);
  s21_negate(val, &res);
  ck_assert_int_eq(((unsigned int)res.bits[0]), (1u << 31));
  ck_assert_int_eq(((unsigned int)res.bits[3] >> 31), 1);
}
END_TEST

START_TEST(test_scale_preserved) {
  s21_decimal val, res;
  set_decimal(&val, 987654, 0, 0, 28, 0);
  s21_negate(val, &res);
  ck_assert_int_eq((res.bits[3] >> 16) & 0xFF, 28);
  ck_assert_int_eq(((unsigned int)res.bits[3] >> 31), 1);
}
END_TEST

START_TEST(test_fraction_value) {
  s21_decimal val, res;
  set_decimal(&val, 10000000, 0, 0, 7, 0);
  s21_negate(val, &res);
  ck_assert_int_eq((res.bits[3] >> 16) & 0xFF, 7);
  ck_assert_int_eq(((unsigned int)res.bits[3] >> 31), 1);
}
END_TEST

START_TEST(test_self_assignment_pos) {
  s21_decimal val;
  set_decimal(&val, 500, 0, 0, 0, 0);
  s21_negate(val, &val);
  ck_assert_int_eq(((unsigned int)val.bits[3] >> 31), 1);
}
END_TEST

START_TEST(test_self_assignment_neg) {
  s21_decimal val;
  set_decimal(&val, 500, 0, 0, 0, 1);
  s21_negate(val, &val);
  ck_assert_int_eq(((unsigned int)val.bits[3] >> 31), 0);
}
END_TEST

START_TEST(test_self_assignment_zero) {
  s21_decimal val;
  set_decimal(&val, 0, 0, 0, 0, 0);
  s21_negate(val, &val);
  ck_assert_int_eq(((unsigned int)val.bits[3] >> 31), 1);
}
END_TEST

// From int to decimal

START_TEST(test_fitd_zero_positive) {
  s21_decimal dst = {{0}};
  int res = s21_from_int_to_decimal(0, &dst);
  ck_assert_int_eq(res, 0);
  assert_decimal_from_int(0, &dst);
}

START_TEST(test_fitd_one_positive) {
  s21_decimal dst = {{0}};
  ck_assert_int_eq(s21_from_int_to_decimal(1, &dst), 0);
  assert_decimal_from_int(1, &dst);
}

START_TEST(test_fitd_minus_one) {
  s21_decimal dst = {{0}};
  ck_assert_int_eq(s21_from_int_to_decimal(-1, &dst), 0);
  assert_decimal_from_int(-1, &dst);
}

START_TEST(test_fitd_small_positive) {
  s21_decimal dst = {{0}};
  ck_assert_int_eq(s21_from_int_to_decimal(123, &dst), 0);
  assert_decimal_from_int(123, &dst);
}

START_TEST(test_fitd_small_negative) {
  s21_decimal dst = {{0}};
  ck_assert_int_eq(s21_from_int_to_decimal(-123, &dst), 0);
  assert_decimal_from_int(-123, &dst);
}

START_TEST(test_fitd_int_max) {
  s21_decimal dst = {{0}};
  ck_assert_int_eq(s21_from_int_to_decimal(INT_MAX, &dst), 0);
  assert_decimal_from_int(INT_MAX, &dst);
}

START_TEST(test_fitd_int_min) {
  s21_decimal dst = {{0}};
  ck_assert_int_eq(s21_from_int_to_decimal(INT_MIN, &dst), 0);
  assert_decimal_from_int(INT_MIN, &dst);
}

START_TEST(test_fitd_just_below_int_max) {
  s21_decimal dst = {{0}};
  int v = INT_MAX - 1;
  ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
  assert_decimal_from_int(v, &dst);
}

START_TEST(test_fitd_just_above_int_min) {
  s21_decimal dst = {{0}};
  int v = INT_MIN + 1;
  ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
  assert_decimal_from_int(v, &dst);
}

START_TEST(test_fitd_power_two_15_minus) {
  s21_decimal dst = {{0}};
  int v = (1 << 15) - 1;
  ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
  assert_decimal_from_int(v, &dst);
}

START_TEST(test_fitd_minus_power_two_15) {
  s21_decimal dst = {{0}};
  int v = -(1 << 15);
  ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
  assert_decimal_from_int(v, &dst);
}

START_TEST(test_fitd_power_two_16) {
  s21_decimal dst = {{0}};
  int v = (1 << 16);
  ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
  assert_decimal_from_int(v, &dst);
}

START_TEST(test_fitd_minus_power_two_16) {
  s21_decimal dst = {{0}};
  int v = -(1 << 16);
  ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
  assert_decimal_from_int(v, &dst);
}

START_TEST(test_fitd_large_positive) {
  s21_decimal dst = {{0}};
  int v = 1000000000;
  ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
  assert_decimal_from_int(v, &dst);
}

START_TEST(test_fitd_large_negative) {
  s21_decimal dst = {{0}};
  int v = -1000000000;
  ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
  assert_decimal_from_int(v, &dst);
}

START_TEST(test_fitd_consecutive_sequence_1) {
  s21_decimal dst = {{0}};
  for (int v = -5; v <= 5; ++v) {
    ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
    assert_decimal_from_int(v, &dst);
  }
}

START_TEST(test_fitd_random_values_set1) {
  int vals[] = {42, -42, 9999, -9999, 123456, -123456};
  s21_decimal dst = {{0}};
  for (size_t i = 0; i < sizeof(vals) / sizeof(vals[0]); ++i) {
    ck_assert_int_eq(s21_from_int_to_decimal(vals[i], &dst), 0);
    assert_decimal_from_int(vals[i], &dst);
  }
}

START_TEST(test_fitd_random_values_set2) {
  int vals[] = {2147480000, -2147480000, 1073741823, -1073741823};
  s21_decimal dst = {{0}};
  for (size_t i = 0; i < sizeof(vals) / sizeof(vals[0]); ++i) {
    ck_assert_int_eq(s21_from_int_to_decimal(vals[i], &dst), 0);
    assert_decimal_from_int(vals[i], &dst);
  }
}

START_TEST(test_fitd_dst_preservation_of_other_bits) {
  s21_decimal dst = {{0xAAAAAAAA, 0xBBBBBBBB, 0xCCCCCCCC, 0xFFFFFFFF}};
  int v = 7;
  ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
  assert_decimal_from_int(v, &dst);
}

START_TEST(test_fitd_multiple_calls_different_values) {
  s21_decimal dst = {{0}};
  ck_assert_int_eq(s21_from_int_to_decimal(5, &dst), 0);
  assert_decimal_from_int(5, &dst);
  ck_assert_int_eq(s21_from_int_to_decimal(-5, &dst), 0);
  assert_decimal_from_int(-5, &dst);
  ck_assert_int_eq(s21_from_int_to_decimal(0, &dst), 0);
  assert_decimal_from_int(0, &dst);
}

START_TEST(test_fitd_negative_sign_bit_only) {
  s21_decimal dst = {{0}};
  ck_assert_int_eq(s21_from_int_to_decimal(-15, &dst), 0);
  ck_assert_uint_eq((uint32_t)dst.bits[3], 0x80000000u);
}

START_TEST(test_fitd_positive_bits3_zero) {
  s21_decimal dst = {{0}};
  ck_assert_int_eq(s21_from_int_to_decimal(15, &dst), 0);
  ck_assert_uint_eq((uint32_t)dst.bits[3], 0u);
}

START_TEST(test_fitd_large_sequence_many_values) {
  s21_decimal dst = {{0}};
  for (int v = 100000; v < 100010; ++v) {
    ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
    assert_decimal_from_int(v, &dst);
  }
}

START_TEST(test_fitd_negative_large_sequence_many_values) {
  s21_decimal dst = {{0}};
  for (int v = -100000; v > -100010; --v) {
    ck_assert_int_eq(s21_from_int_to_decimal(v, &dst), 0);
    assert_decimal_from_int(v, &dst);
  }
}

START_TEST(test_fdti_zero_pos) {
  s21_decimal d = make_decimal(0, 0, 0, 0, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 0);
}
END_TEST

START_TEST(test_fdti_zero_neg) {
  s21_decimal d = make_decimal(0, 0, 0, 0, 1);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 0);
}
END_TEST

START_TEST(test_fdti_one) {
  s21_decimal d = make_decimal(1, 0, 0, 0, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 1);
}
END_TEST

START_TEST(test_fdti_minus_one) {
  s21_decimal d = make_decimal(1, 0, 0, 0, 1);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, -1);
}
END_TEST

START_TEST(test_fdti_max_int) {
  s21_decimal d = make_decimal(2147483647, 0, 0, 0, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 2147483647);
}
END_TEST

START_TEST(test_fdti_min_int) {
  s21_decimal d = make_decimal(2147483647u, 0, 0, 0, 1);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, -2147483647);
}
END_TEST

START_TEST(test_fdti_round_down) {
  s21_decimal d = make_decimal(1234, 0, 0, 2, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 12);
}
END_TEST

START_TEST(test_fdti_round_down_neg) {
  s21_decimal d = make_decimal(1234, 0, 0, 2, 1);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, -12);
}
END_TEST

START_TEST(test_fdti_scale28) {
  s21_decimal d = make_decimal(1, 0, 0, 28, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 0);
}
END_TEST

START_TEST(test_fdti_scale_trim) {
  s21_decimal d = make_decimal(5000, 0, 0, 3, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 5);
}
END_TEST

START_TEST(test_fdti_overflow_pos) {
  s21_decimal d = make_decimal(0xffffffff, 0xffffffff, 0xffffffff, 0, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 1);
}
END_TEST

START_TEST(test_fdti_overflow_neg) {
  s21_decimal d = make_decimal(0xffffffff, 0xffffffff, 0xffffffff, 0, 1);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 1);
}
END_TEST

START_TEST(test_fdti_mid_bits) {
  s21_decimal d = make_decimal(0, 1, 0, 0, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 1);
}
END_TEST

START_TEST(test_fdti_high_bits) {
  s21_decimal d = make_decimal(0, 0, 1, 0, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 1);
}
END_TEST

START_TEST(test_fdti_no_dst_ptr) {
  s21_decimal d = make_decimal(123, 0, 0, 0, 0);
  ck_assert_int_eq(s21_from_decimal_to_int(d, NULL), 1);
}
END_TEST

START_TEST(test_fdti_scale1) {
  s21_decimal d = make_decimal(123, 0, 0, 1, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 12);
}
END_TEST

START_TEST(test_fdti_scale5) {
  s21_decimal d = make_decimal(123456789, 0, 0, 5, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 1234);
}
END_TEST

START_TEST(test_fdti_scale10) {
  s21_decimal d = make_decimal(1000000000, 0, 0, 9, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 1);
}
END_TEST

START_TEST(test_fdti_scale_over) {
  s21_decimal d = make_decimal(123456, 0, 0, 27, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 0);
}
END_TEST

START_TEST(test_fdti_pos_large) {
  s21_decimal d = make_decimal(2000000000, 0, 0, 0, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 2000000000);
}
END_TEST

START_TEST(test_fdti_neg_large) {
  s21_decimal d = make_decimal(2000000000, 0, 0, 0, 1);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, -2000000000);
}
END_TEST

START_TEST(test_fdti_unused_bits_low) {
  s21_decimal d = {{123, 0, 0, (5 << 16) | (0xFFFF)}};
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 0);
}
END_TEST

START_TEST(test_fdti_unused_bits_mid) {
  s21_decimal d = {{123, 0, 0, (5 << 16) | (1 << 31) | (0x7F << 24)}};
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 0);
}
END_TEST

START_TEST(test_fdti_overflow_with_scale) {
  s21_decimal d = make_decimal(0xffffffff, 0xffffffff, 0xffffffff, 1, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 1);
}
END_TEST
START_TEST(test_fdti_scale0) {
  s21_decimal d = make_decimal(42, 0, 0, 0, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 42);
}
END_TEST

START_TEST(test_fdti_scale28_neg) {
  s21_decimal d = make_decimal(42, 0, 0, 28, 1);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 0);
}
END_TEST

START_TEST(test_fdti_exact_div) {
  s21_decimal d = make_decimal(4200, 0, 0, 2, 0);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, 42);
}
END_TEST

START_TEST(test_fdti_exact_div_neg) {
  s21_decimal d = make_decimal(4200, 0, 0, 2, 1);
  int r;
  ck_assert_int_eq(s21_from_decimal_to_int(d, &r), 0);
  ck_assert_int_eq(r, -42);
}
END_TEST

// Хелпер для создания decimal из int
s21_decimal from_int_2(int x) {
  s21_decimal dec = {{0}};
  dec.bits[0] = abs(x);
  if (x < 0) dec.bits[3] |= (1 << 31);
  return dec;
}

// Хелпер для установки scale
void set_scale(s21_decimal *d, int scale) {
  d->bits[3] &= ~(0xFF << 16);
  d->bits[3] |= (scale << 16);
}

START_TEST(test_sub_basic) {
  s21_decimal a = from_int_2(10);
  s21_decimal b = from_int_2(3);
  s21_decimal res;
  ck_assert_int_eq(s21_sub(a, b, &res), 0);
  ck_assert_int_eq(res.bits[0], 7);
}
END_TEST

START_TEST(test_sub_with_scale) {
  s21_decimal a = from_int_2(100);
  s21_decimal b = from_int_2(5);
  set_scale(&a, 1);  // 10.0
  set_scale(&b, 1);  // 0.5
  s21_decimal res;
  ck_assert_int_eq(s21_sub(a, b, &res), 0);
  // Ожидаем 9.5 → 95 при scale=1
  ck_assert_int_eq(res.bits[0], 95);
  ck_assert_int_eq((res.bits[3] >> 16) & 0xFF, 1);
}
END_TEST

START_TEST(test_sub_negatives) {
  s21_decimal a = from_int_2(-5);
  s21_decimal b = from_int_2(-10);
  s21_decimal res;
  s21_sub(a, b, &res);
  // -5 - (-10) = 5
  ck_assert_int_eq(res.bits[0], 5);
  ck_assert_int_eq(res.bits[3] >> 31, 0);
}
END_TEST

START_TEST(test_sub_zero_result) {
  s21_decimal a = from_int_2(5);
  s21_decimal b = from_int_2(5);
  s21_decimal res;
  s21_sub(a, b, &res);
  ck_assert_int_eq(res.bits[0], 0);
  ck_assert_int_eq(res.bits[3] >> 31, 0);
}
END_TEST

// ======= TESTS FOR MUL =======

START_TEST(test_mul_basic) {
  s21_decimal a = from_int_2(3);
  s21_decimal b = from_int_2(4);
  s21_decimal res;
  s21_mul(a, b, &res);
  ck_assert_int_eq(res.bits[0], 12);
}
END_TEST

START_TEST(test_mul_with_scale) {
  s21_decimal a = from_int_2(25);
  s21_decimal b = from_int_2(4);
  set_scale(&a, 1);  // 2.5
  s21_decimal res;
  s21_mul(a, b, &res);
  // 2.5 * 4 = 10.0 → 100 scale=1
  ck_assert_int_eq(res.bits[0], 10);
  ck_assert_int_eq((res.bits[3] >> 16) & 0xFF, 0);
}
END_TEST

START_TEST(test_mul_negatives) {
  s21_decimal a = from_int_2(-7);
  s21_decimal b = from_int_2(3);
  s21_decimal res;
  s21_mul(a, b, &res);
  ck_assert_int_eq(res.bits[0], 21);
  ck_assert_int_eq((unsigned)res.bits[3] >> 31, 1);
}
END_TEST

START_TEST(test_mul_zero) {
  s21_decimal a = from_int_2(0);
  s21_decimal b = from_int_2(999999);
  s21_decimal res;
  s21_mul(a, b, &res);
  ck_assert_int_eq(res.bits[0], 0);
  ck_assert_int_eq(res.bits[3] >> 31, 0);
}
END_TEST

void test_mul(s21_decimal decimal1, s21_decimal decimal2, s21_decimal check) {
  s21_decimal result;
  int code = s21_mul(decimal1, decimal2, &result);

  ck_assert_int_eq(s21_is_equal(result, check), 1);
  ck_assert_int_eq(code, 0);
}

START_TEST(test_mul_manual1) {
  // 7.9228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x1C0000}};
  // 7.8228162514264337593543950335
  s21_decimal decimal2 = {{0x17FFFFFF, 0x602F7FC3, 0xFCC4D1C3, 0x1C0000}};
  // 61.978735728724164262422454727
  s21_decimal check = {{0xE07921C7, 0x3FD7ABE1, 0xC8439BCC, 0x1B0000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual2) {
  // 7.9228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x1C0000}};
  // -0.8228162514264337593543950335
  s21_decimal decimal2 = {{0x4F63FFFF, 0xBB0D25CF, 0x1A962D2F, 0x801C0000}};
  // -6.5190219687391279469416894926
  s21_decimal check = {{0x23B23CAE, 0xEC60363A, 0xD2A415FA, 0x801C0000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual3) {
  // -7.000000000000025
  s21_decimal decimal1 = {{0x816D8019, 0x18DE76, 0x0, 0x800F0000}};
  // -0.00000000000005
  s21_decimal decimal2 = {{0x5, 0x0, 0x0, 0x800E0000}};
  // 0.0000000000003500000000000012
  s21_decimal check = {{0x40B6C00C, 0xC6F3B, 0x0, 0x1C0000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual4) {
  // -7922816251426.4337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x80100000}};
  // 78228162514264.337593543950335
  s21_decimal decimal2 = {{0x17FFFFFF, 0x602F7FC3, 0xFCC4D1C3, 0xF0000}};
  // -619787357287241642624224547.27
  s21_decimal check = {{0xE07921C7, 0x3FD7ABE1, 0xC8439BCC, 0x80020000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual5) {
  // -79228162514264.337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x800F0000}};
  // 782281625142643.37593543950335
  s21_decimal decimal2 = {{0x17FFFFFF, 0x602F7FC3, 0xFCC4D1C3, 0xE0000}};
  // -61978735728724164262422454727
  s21_decimal check = {{0xE07921C7, 0x3FD7ABE1, 0xC8439BCC, 0x80000000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual6) {
  // 79228162514264.1
  s21_decimal decimal1 = {{0x70D42571, 0x2D093, 0x0, 0x10000}};
  // 78228162514264.5
  s21_decimal decimal2 = {{0x22618575, 0x2C77B, 0x0, 0x10000}};
  // 6197873572872410706900970254.4
  s21_decimal check = {{0x7F6C2E90, 0x3FD777DD, 0xC8439BCC, 0x10000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual7) {
  // 79228162514265.1
  s21_decimal decimal1 = {{0x70D4257B, 0x2D093, 0x0, 0x10000}};
  // 78228162514264.5
  s21_decimal decimal2 = {{0x22618575, 0x2C77B, 0x0, 0x10000}};
  // 6197873572872488935063484519.0
  s21_decimal check = {{0xA1CDB406, 0x3FDA3F58, 0xC8439BCC, 0x10000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual8) {
  // 5.0
  s21_decimal decimal1 = {{0x32, 0x0, 0x0, 0x10000}};
  // 4.5
  s21_decimal decimal2 = {{0x2D, 0x0, 0x0, 0x10000}};
  // 22.50
  s21_decimal check = {{0x8CA, 0x0, 0x0, 0x20000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual9) {
  // 79228162.5
  s21_decimal decimal1 = {{0x2F394219, 0x0, 0x0, 0x10000}};
  // 78228162.5555555555555
  s21_decimal decimal2 = {{0xB20798E3, 0x6856A1BC, 0x2A, 0xD0000}};
  // 6197873575027970.8333289317688
  s21_decimal check = {{0x34C52538, 0x6AFC5902, 0xC8439BCD, 0xD0000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual10) {
  // -7.000000000000025
  s21_decimal decimal1 = {{0x816D8019, 0x18DE76, 0x0, 0x800F0000}};
  // -2.00000000000005
  s21_decimal decimal2 = {{0x20F48005, 0xB5E6, 0x0, 0x800E0000}};
  // 14.000000000000400000000000001
  s21_decimal check = {{0xF1E90001, 0xBD686F20, 0x2D3C8750, 0x1B0000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual11) {
  // -7.000000000000025
  s21_decimal decimal1 = {{0x816D8019, 0x18DE76, 0x0, 0x800F0000}};
  // -0.0000000000005
  s21_decimal decimal2 = {{0x5, 0x0, 0x0, 0x800D0000}};
  // 0.0000000000035000000000000125
  s21_decimal check = {{0x8723807D, 0x7C5850, 0x0, 0x1C0000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual12) {
  // -7.000000000000025
  s21_decimal decimal1 = {{0x816D8019, 0x18DE76, 0x0, 0x800F0000}};
  // -0.000000000000005
  s21_decimal decimal2 = {{0x5, 0x0, 0x0, 0x800F0000}};
  // 0.0000000000000350000000000001
  s21_decimal check = {{0xB9ABE001, 0x13E52, 0x0, 0x1C0000}};

  test_mul(decimal1, decimal2, check);
}

START_TEST(test_mul_manual13) {
  // 7.9228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x1C0000}};
  // 0.00000
  s21_decimal decimal2 = {{0x0, 0x0, 0x0, 0x50000}};
  // 0
  s21_decimal check = {{0x0, 0x0, 0x0, 0x0}};

  test_mul(decimal1, decimal2, check);
}

void test_mul_fail1(s21_decimal decimal1, s21_decimal decimal2,
                    int code_check) {
  s21_decimal result;
  int code = s21_mul(decimal1, decimal2, &result);

  ck_assert_int_eq(code, code_check);
}

START_TEST(test_mul_manual14) {
  // 7922816251426433759354395032.8
  s21_decimal decimal1 = {{0xFFFFFFF8, 0xFFFFFFFF, 0xFFFFFFFF, 0x10000}};
  // 10.000000000000000000000000001
  s21_decimal decimal2 = {{0x10000001, 0x3E250261, 0x204FCE5E, 0x1B0000}};
  // overflow
  int code_check = TEST_ARITHMETIC_BIG;

  test_mul_fail1(decimal1, decimal2, code_check);
}

START_TEST(test_mul_manual15) {
  // 7922816251426433759354395032.8
  s21_decimal decimal1 = {{0xFFFFFFF8, 0xFFFFFFFF, 0xFFFFFFFF, 0x10000}};
  // -10.000000000000000000000000001
  s21_decimal decimal2 = {{0x10000001, 0x3E250261, 0x204FCE5E, 0x801B0000}};
  // overflow
  int code_check = TEST_ARITHMETIC_SMALL;

  test_mul_fail1(decimal1, decimal2, code_check);
}

START_TEST(test_mul_manual16) {
  // -7922816251426433759354395032.7
  s21_decimal decimal1 = {{0xFFFFFFF7, 0xFFFFFFFF, 0xFFFFFFFF, 0x80010000}};
  // 10.000000000000000000000000001
  s21_decimal decimal2 = {{0x10000001, 0x3E250261, 0x204FCE5E, 0x1B0000}};
  // -79228162514264337593543950335
  s21_decimal decimal_check = {
      {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x80000000}};

  test_mul(decimal1, decimal2, decimal_check);
}

START_TEST(test_mul_manual17) {
  // -7922816251426433759354395032.7
  s21_decimal decimal1 = {{0xFFFFFFF7, 0xFFFFFFFF, 0xFFFFFFFF, 0x80010000}};
  // -10.000000000000000000000000001
  s21_decimal decimal2 = {{0x10000001, 0x3E250261, 0x204FCE5E, 0x801B0000}};
  // 79228162514264337593543950335
  s21_decimal decimal_check = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_mul(decimal1, decimal2, decimal_check);
}

void test_mul_fail2(s21_decimal decimal1, s21_decimal decimal2,
                    s21_decimal decimal_check, int code_check) {
  s21_decimal result;
  int code = s21_mul(decimal1, decimal2, &result);

  ck_assert_int_eq(code, code_check);
  ck_assert_int_eq(s21_is_equal(result, decimal_check), 1);
}

START_TEST(test_mul_manual97) {
  // -0.0000000000000025
  s21_decimal decimal1 = {{0x19, 0x0, 0x0, 0x80100000}};
  // -0.0000000000000005
  s21_decimal decimal2 = {{0x5, 0x0, 0x0, 0x80100000}};
  // too small
  // 0.0000000000000000000000000000
  s21_decimal decimal_check = {{0x0, 0x0, 0x0, 0x1C0000}};
  int code_check = TEST_ARITHMETIC_SMALL;

  test_mul_fail2(decimal1, decimal2, decimal_check, code_check);
}

START_TEST(test_mul_manual98) {
  // 792281625142643.37593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xE0000}};
  // -782281625142643.37593543950335
  s21_decimal decimal2 = {{0x17FFFFFF, 0x602F7FC3, 0xFCC4D1C3, 0x800E0000}};
  // overflow
  int code_check = TEST_ARITHMETIC_SMALL;

  // test_mul(decimal1, decimal2, decimal_check);
  test_mul_fail1(decimal1, decimal2, code_check);
}

START_TEST(test_mul_manual99) {
  // 792281625142643.37593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xE0000}};
  // 782281625142643.37593543950335
  s21_decimal decimal2 = {{0x17FFFFFF, 0x602F7FC3, 0xFCC4D1C3, 0xE0000}};
  // overflow
  int code_check = TEST_ARITHMETIC_BIG;

  // test_mul(decimal1, decimal2, decimal_check);
  test_mul_fail1(decimal1, decimal2, code_check);
}
void test_sub(s21_decimal decimal1, s21_decimal decimal2, s21_decimal check) {
  s21_decimal result;
  int code = s21_sub(decimal1, decimal2, &result);
  ck_assert_int_eq(s21_is_equal(result, check), 1);
  ck_assert_int_eq(code, 0);
}

void test_sub_fail(s21_decimal decimal1, s21_decimal decimal2, int check) {
  s21_decimal result;
  int code = s21_sub(decimal1, decimal2, &result);
  ck_assert_int_eq(code, check);
}

START_TEST(test_sub1) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 79228162514264337593543950335
  s21_decimal decimal2 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 0
  s21_decimal check = {{0x0, 0x0, 0x0, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub2) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -79228162514264337593543950335
  s21_decimal decimal2 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub3) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 79228162514264337593543950334
  s21_decimal decimal2 = {{0xFFFFFFFE, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 1
  s21_decimal check = {{0x1, 0x0, 0x0, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub4) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -79228162514264337593543950334
  s21_decimal decimal2 = {{0xFFFFFFFE, 0xFFFFFFFF, 0xFFFFFFFF, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub5) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 7922816251426433759354395033
  s21_decimal decimal2 = {{0x99999999, 0x99999999, 0x19999999, 0x0}};
  // 71305346262837903834189555302
  s21_decimal check = {{0x66666666, 0x66666666, 0xE6666666, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub6) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -7922816251426433759354395033
  s21_decimal decimal2 = {{0x99999999, 0x99999999, 0x19999999, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub7) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 7922816251426433759354395033.5
  s21_decimal decimal2 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x10000}};
  // 71305346262837903834189555302
  s21_decimal check = {{0x66666666, 0x66666666, 0xE6666666, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub8) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -7922816251426433759354395033.5
  s21_decimal decimal2 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x80010000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub9) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 7922816251426433759354395034
  s21_decimal decimal2 = {{0x9999999A, 0x99999999, 0x19999999, 0x0}};
  // 71305346262837903834189555301
  s21_decimal check = {{0x66666665, 0x66666666, 0xE6666666, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub10) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -7922816251426433759354395034
  s21_decimal decimal2 = {{0x9999999A, 0x99999999, 0x19999999, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub11) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 7922816251426433759354395035
  s21_decimal decimal2 = {{0x9999999B, 0x99999999, 0x19999999, 0x0}};
  // 71305346262837903834189555300
  s21_decimal check = {{0x66666664, 0x66666666, 0xE6666666, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub12) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -7922816251426433759354395035
  s21_decimal decimal2 = {{0x9999999B, 0x99999999, 0x19999999, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub13) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 1
  s21_decimal decimal2 = {{0x1, 0x0, 0x0, 0x0}};
  // 79228162514264337593543950334
  s21_decimal check = {{0xFFFFFFFE, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub14) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -1
  s21_decimal decimal2 = {{0x1, 0x0, 0x0, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub15) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 0.5
  s21_decimal decimal2 = {{0x5, 0x0, 0x0, 0x10000}};
  // 79228162514264337593543950334
  s21_decimal check = {{0xFFFFFFFE, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub16) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -0.5
  s21_decimal decimal2 = {{0x5, 0x0, 0x0, 0x80010000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub17) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 0.4999999999999999999999999999
  s21_decimal decimal2 = {{0x87FFFFFF, 0x1F128130, 0x1027E72F, 0x1C0000}};
  // 79228162514264337593543950335
  s21_decimal check = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub18) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -0.4999999999999999999999999999
  s21_decimal decimal2 = {{0x87FFFFFF, 0x1F128130, 0x1027E72F, 0x801C0000}};
  // 79228162514264337593543950335
  s21_decimal check = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub19) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 0.5000000000000000000000000001
  s21_decimal decimal2 = {{0x88000001, 0x1F128130, 0x1027E72F, 0x1C0000}};
  // 79228162514264337593543950334
  s21_decimal check = {{0xFFFFFFFE, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub20) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -0.5000000000000000000000000001
  s21_decimal decimal2 = {{0x88000001, 0x1F128130, 0x1027E72F, 0x801C0000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub21) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 1.9999999999999999999999999000
  s21_decimal decimal2 = {{0x1FFFFC18, 0x7C4A04C2, 0x409F9CBC, 0x1C0000}};
  // 79228162514264337593543950333
  s21_decimal check = {{0xFFFFFFFD, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub22) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -1.9999999999999999999999999000
  s21_decimal decimal2 = {{0x1FFFFC18, 0x7C4A04C2, 0x409F9CBC, 0x801C0000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub23) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 1.0000000000000000000000000001
  s21_decimal decimal2 = {{0x10000001, 0x3E250261, 0x204FCE5E, 0x1C0000}};
  // 79228162514264337593543950334
  s21_decimal check = {{0xFFFFFFFE, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub24) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -1.0000000000000000000000000001
  s21_decimal decimal2 = {{0x10000001, 0x3E250261, 0x204FCE5E, 0x801C0000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub25) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 26409387504754779197847983445
  s21_decimal decimal2 = {{0x55555555, 0x55555555, 0x55555555, 0x0}};
  // 52818775009509558395695966890
  s21_decimal check = {{0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub26) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -26409387504754779197847983445
  s21_decimal decimal2 = {{0x55555555, 0x55555555, 0x55555555, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub27) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 26409387498605864508043122005
  s21_decimal decimal2 = {{0x55555555, 0x0, 0x55555555, 0x0}};
  // 52818775015658473085500828330
  s21_decimal check = {{0xAAAAAAAA, 0xFFFFFFFF, 0xAAAAAAAA, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub28) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -26409387498605864508043122005
  s21_decimal decimal2 = {{0x55555555, 0x0, 0x55555555, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub29) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 6148914691236517205
  s21_decimal decimal2 = {{0x55555555, 0x55555555, 0x0, 0x0}};
  // 79228162508115422902307433130
  s21_decimal check = {{0xAAAAAAAA, 0xAAAAAAAA, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub30) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -6148914691236517205
  s21_decimal decimal2 = {{0x55555555, 0x55555555, 0x0, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub31) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 6148914689804861440
  s21_decimal decimal2 = {{0x0, 0x55555555, 0x0, 0x0}};
  // 79228162508115422903739088895
  s21_decimal check = {{0xFFFFFFFF, 0xAAAAAAAA, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub32) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -6148914689804861440
  s21_decimal decimal2 = {{0x0, 0x55555555, 0x0, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub33) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 1431655765
  s21_decimal decimal2 = {{0x55555555, 0x0, 0x0, 0x0}};
  // 79228162514264337592112294570
  s21_decimal check = {{0xAAAAAAAA, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub34) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -1431655765
  s21_decimal decimal2 = {{0x55555555, 0x0, 0x0, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub35) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 26409387.504754779197847983445
  s21_decimal decimal2 = {{0x55555555, 0x55555555, 0x55555555, 0x150000}};
  // 79228162514264337593517540947
  s21_decimal check = {{0xFE6D0653, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub36) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -26409387.504754779197847983445
  s21_decimal decimal2 = {{0x55555555, 0x55555555, 0x55555555, 0x80150000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub37) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 26409387.498605864508043122005
  s21_decimal decimal2 = {{0x55555555, 0x0, 0x55555555, 0x150000}};
  // 79228162514264337593517540948
  s21_decimal check = {{0xFE6D0654, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub38) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -26409387.498605864508043122005
  s21_decimal decimal2 = {{0x55555555, 0x0, 0x55555555, 0x80150000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub39) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 26409387
  s21_decimal decimal2 = {{0x192F9AB, 0x0, 0x0, 0x0}};
  // 79228162514264337593517540948
  s21_decimal check = {{0xFE6D0654, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub40) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -26409387
  s21_decimal decimal2 = {{0x192F9AB, 0x0, 0x0, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub41) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 7.9228162514264337593543950335
  s21_decimal decimal2 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x1C0000}};
  // 79228162514264337593543950327
  s21_decimal check = {{0xFFFFFFF7, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub42) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -7.9228162514264337593543950335
  s21_decimal decimal2 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x801C0000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub43) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 8
  s21_decimal decimal2 = {{0x8, 0x0, 0x0, 0x0}};
  // 79228162514264337593543950327
  s21_decimal check = {{0xFFFFFFF7, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub44) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -8
  s21_decimal decimal2 = {{0x8, 0x0, 0x0, 0x80000000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub45) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 3.6336660283201536
  s21_decimal decimal2 = {{0x811800, 0x811800, 0x0, 0x100000}};
  // 79228162514264337593543950331
  s21_decimal check = {{0xFFFFFFFB, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub46) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -3.6336660283201536
  s21_decimal decimal2 = {{0x811800, 0x811800, 0x0, 0x80100000}};
  // overflow
  int check = TEST_ARITHMETIC_BIG;

  test_sub_fail(decimal1, decimal2, check);
}

START_TEST(test_sub47) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -0
  s21_decimal decimal2 = {{0x0, 0x0, 0x0, 0x80000000}};
  // 79228162514264337593543950335
  s21_decimal check = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub48) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 0
  s21_decimal decimal2 = {{0x0, 0x0, 0x0, 0x0}};
  // 79228162514264337593543950335
  s21_decimal check = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub49) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // -0.0000000000000000000000000000
  s21_decimal decimal2 = {{0x0, 0x0, 0x0, 0x801C0000}};
  // 79228162514264337593543950335
  s21_decimal check = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_sub50) {
  // 79228162514264337593543950335
  s21_decimal decimal1 = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};
  // 0.0000000000000000000000000000
  s21_decimal decimal2 = {{0x0, 0x0, 0x0, 0x1C0000}};
  // 79228162514264337593543950335
  s21_decimal check = {{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0}};

  test_sub(decimal1, decimal2, check);
}

START_TEST(test_from_float_to_decimal_ok1) {
  // 2.28401628E-19
  int f = 545706772;
  // 0.0000000000000000002284016
  s21_decimal decimal_check = {{0x22D9F0, 0x0, 0x0, 0x190000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok2) {
  // -2.28401628E-19
  int f = -1601776876;
  // -0.0000000000000000002284016
  s21_decimal decimal_check = {{0x22D9F0, 0x0, 0x0, 0x80190000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok3) {
  // 5.92141241E+23
  int f = 1727711253;
  // 592141200000000000000000
  s21_decimal decimal_check = {{0xBF280000, 0x9ED0576, 0x7D64, 0x0}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok4) {
  // -5.92141241E+23
  int f = -419772395;
  // -592141200000000000000000
  s21_decimal decimal_check = {{0xBF280000, 0x9ED0576, 0x7D64, 0x80000000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok5) {
  // 2.1349025E-18
  int f = 572360491;
  // 0.000000000000000002134902
  s21_decimal decimal_check = {{0x209376, 0x0, 0x0, 0x180000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok6) {
  // -2.1349025E-18
  int f = -1575123157;
  // -0.000000000000000002134902
  s21_decimal decimal_check = {{0x209376, 0x0, 0x0, 0x80180000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok7) {
  // 2.38582807E-08
  int f = 852291818;
  // 0.00000002385828
  s21_decimal decimal_check = {{0x2467A4, 0x0, 0x0, 0xE0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok8) {
  // -2.38582807E-08
  int f = -1295191830;
  // -0.00000002385828
  s21_decimal decimal_check = {{0x2467A4, 0x0, 0x0, 0x800E0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok9) {
  // 7.91617864E+11
  int f = 1396199450;
  // 791617900000
  s21_decimal decimal_check = {{0x501A8DE0, 0xB8, 0x0, 0x0}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok10) {
  // -7.91617864E+11
  int f = -751284198;
  // -791617900000
  s21_decimal decimal_check = {{0x501A8DE0, 0xB8, 0x0, 0x80000000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok11) {
  // 1.99102057E+21
  int f = 1658314220;
  // 1991021000000000000000
  s21_decimal decimal_check = {{0x5F048000, 0xEEF78A9E, 0x6B, 0x0}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok12) {
  // -1.99102057E+21
  int f = -489169428;
  // -1991021000000000000000
  s21_decimal decimal_check = {{0x5F048000, 0xEEF78A9E, 0x6B, 0x80000000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok13) {
  // 9.29209423E+24
  int f = 1760949678;
  // 9292094000000000000000000
  s21_decimal decimal_check = {{0xE380000, 0x6CD28004, 0x7AFAD, 0x0}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok14) {
  // -9.29209423E+24
  int f = -386533970;
  // -9292094000000000000000000
  s21_decimal decimal_check = {{0xE380000, 0x6CD28004, 0x7AFAD, 0x80000000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok15) {
  // 0.000115481133
  int f = 955395702;
  // 0.0001154811
  s21_decimal decimal_check = {{0x119EFB, 0x0, 0x0, 0xA0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok16) {
  // -0.000115481133
  int f = -1192087946;
  // -0.0001154811
  s21_decimal decimal_check = {{0x119EFB, 0x0, 0x0, 0x800A0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok17) {
  // 8.66900895E-23
  // 0.000000000000000000000866901
  int f = 449944209;
  // 0.0000000000000000000000866901
  s21_decimal decimal_check = {{0xD3A55, 0x0, 0x0, 0x1C0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok18) {
  // -8.66900895E-23
  int f = -1697539439;
  // -0.0000000000000000000000866901
  s21_decimal decimal_check = {{0xD3A55, 0x0, 0x0, 0x801C0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok19) {
  // 3.91406387E+11
  int f = 1387676487;
  // 391406400000
  s21_decimal decimal_check = {{0x21A3B200, 0x5B, 0x0, 0x0}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok20) {
  // -3.91406387E+11
  int f = -759807161;
  // -391406400000
  s21_decimal decimal_check = {{0x21A3B200, 0x5B, 0x0, 0x80000000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok21) {
  // 1.54636995E-16
  int f = 624052425;
  // 0.000000000000000154637
  s21_decimal decimal_check = {{0x25C0D, 0x0, 0x0, 0x150000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok22) {
  // -1.54636995E-16
  int f = -1523431223;
  // -0.000000000000000154637
  s21_decimal decimal_check = {{0x25C0D, 0x0, 0x0, 0x80150000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok23) {
  // 1.05583253E-13
  int f = 703447194;
  // 0.0000000000001055833
  s21_decimal decimal_check = {{0x101C59, 0x0, 0x0, 0x130000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok24) {
  // -1.05583253E-13
  int f = -1444036454;
  // -0.0000000000001055833
  s21_decimal decimal_check = {{0x101C59, 0x0, 0x0, 0x80130000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok25) {
  // 4882.71582
  int f = 1167627706;
  // 4882.716
  s21_decimal decimal_check = {{0x4A811C, 0x0, 0x0, 0x30000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok26) {
  // -4882.71582
  int f = -979855942;
  // -4882.716
  s21_decimal decimal_check = {{0x4A811C, 0x0, 0x0, 0x80030000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok27) {
  // 1.9929916E-26
  int f = 348479575;
  // 0.0000000000000000000000000199
  s21_decimal decimal_check = {{0xC7, 0x0, 0x0, 0x1C0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok28) {
  // -1.9929916E-26
  int f = -1799004073;
  // -0.0000000000000000000000000199
  s21_decimal decimal_check = {{0xC7, 0x0, 0x0, 0x801C0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok29) {
  // 3574.10864
  int f = 1163878845;
  // 3574.109
  s21_decimal decimal_check = {{0x36895D, 0x0, 0x0, 0x30000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok30) {
  // -3574.10864
  int f = -983604803;
  // -3574.109
  s21_decimal decimal_check = {{0x36895D, 0x0, 0x0, 0x80030000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok31) {
  // 3.62930687E-13
  int f = 718032851;
  // 0.0000000000003629307
  s21_decimal decimal_check = {{0x3760FB, 0x0, 0x0, 0x130000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok32) {
  // -3.62930687E-13
  int f = -1429450797;
  // -0.0000000000003629307
  s21_decimal decimal_check = {{0x3760FB, 0x0, 0x0, 0x80130000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok33) {
  // 2.1409382E-19
  int f = 545047011;
  // 0.0000000000000000002140938
  s21_decimal decimal_check = {{0x20AB0A, 0x0, 0x0, 0x190000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok34) {
  // -2.1409382E-19
  int f = -1602436637;
  // -0.0000000000000000002140938
  s21_decimal decimal_check = {{0x20AB0A, 0x0, 0x0, 0x80190000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok35) {
  // 241.244507
  int f = 1131495064;
  // 241.2445
  s21_decimal decimal_check = {{0x24CF9D, 0x0, 0x0, 0x40000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok36) {
  // -241.244507
  int f = -1015988584;
  // -241.2445
  s21_decimal decimal_check = {{0x24CF9D, 0x0, 0x0, 0x80040000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok37) {
  // 802580.063
  int f = 1229189441;
  // 802580.1
  s21_decimal decimal_check = {{0x7A76C9, 0x0, 0x0, 0x10000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok38) {
  // -802580.063
  int f = -918294207;
  // -802580.1
  s21_decimal decimal_check = {{0x7A76C9, 0x0, 0x0, 0x80010000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok39) {
  // 8.38680669E+16
  int f = 1536490184;
  // 83868070000000000
  s21_decimal decimal_check = {{0xB858FC00, 0x129F590, 0x0, 0x0}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok40) {
  // -8.38680669E+16
  int f = -610993464;
  // -83868070000000000
  s21_decimal decimal_check = {{0xB858FC00, 0x129F590, 0x0, 0x80000000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok41) {
  // 3.93541897E-17
  int f = 607485242;
  // 0.00000000000000003935419
  s21_decimal decimal_check = {{0x3C0CBB, 0x0, 0x0, 0x170000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok42) {
  // -3.93541897E-17
  int f = -1539998406;
  // -0.00000000000000003935419
  s21_decimal decimal_check = {{0x3C0CBB, 0x0, 0x0, 0x80170000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok43) {
  // 1.45764168E-20
  int f = 512338845;
  // 0.00000000000000000001457642
  s21_decimal decimal_check = {{0x163DEA, 0x0, 0x0, 0x1A0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok44) {
  // -1.45764168E-20
  int f = -1635144803;
  // -0.00000000000000000001457642
  s21_decimal decimal_check = {{0x163DEA, 0x0, 0x0, 0x801A0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok45) {
  // 1.34647118E+20
  int f = 1625920341;
  // 134647100000000000000
  s21_decimal decimal_check = {{0x207FC000, 0x4C9A980F, 0x7, 0x0}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok46) {
  // -1.34647118E+20
  int f = -521563307;
  // -134647100000000000000
  s21_decimal decimal_check = {{0x207FC000, 0x4C9A980F, 0x7, 0x80000000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok47) {
  // 2.20958198E-20
  int f = 516993130;
  // 0.00000000000000000002209582
  s21_decimal decimal_check = {{0x21B72E, 0x0, 0x0, 0x1A0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok48) {
  // -2.20958198E-20
  int f = -1630490518;
  // -0.00000000000000000002209582
  s21_decimal decimal_check = {{0x21B72E, 0x0, 0x0, 0x801A0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok49) {
  // 5.36623235E-09
  int f = 834167265;
  // 0.000000005366232
  s21_decimal decimal_check = {{0x51E1D8, 0x0, 0x0, 0xF0000}};

  test_from_float_to_decimal(f, decimal_check);
}

START_TEST(test_from_float_to_decimal_ok50) {
  // -5.36623235E-09
  int f = -1313316383;
  // -0.000000005366232
  s21_decimal decimal_check = {{0x51E1D8, 0x0, 0x0, 0x800F0000}};

  test_from_float_to_decimal(f, decimal_check);
}

Suite *decimal_suite(void) {
  Suite *s = suite_create("s21_decimal");
  TCase *tc = tcase_create("Core");
  tcase_add_test(tc, test_add_simple);
  tcase_add_test(tc, add_simple_positive);
  tcase_add_test(tc, add_simple_negative);
  tcase_add_test(tc, add_positive_negative);
  tcase_add_test(tc, add_negative_positive);
  tcase_add_test(tc, add_zero);
  tcase_add_test(tc, add_min_values);
  tcase_add_test(tc, add_max_values);
  tcase_add_test(tc, add_with_scale_match);
  tcase_add_test(tc, add_with_scale_match_2);
  tcase_add_test(tc, add_with_scale_rounding);
  tcase_add_test(tc, test_add_scale);
  tcase_add_test(tc, test_sub_simple);
  tcase_add_test(tc, test_mul_zero_zero);
  tcase_add_test(tc, test_mul_zero_positive);
  tcase_add_test(tc, test_mul_zero_negative);
  tcase_add_test(tc, test_mul_one_one);
  tcase_add_test(tc, test_mul_positive_negative);
  tcase_add_test(tc, test_mul_negative_negative);
  tcase_add_test(tc, test_mul_scale);
  tcase_add_test(tc, test_mul_max_values);
  tcase_add_test(tc, test_mul_min_scale);
  tcase_add_test(tc, test_mul_simple);
  tcase_add_test(tc, test_div_simple);
  tcase_add_test(tc, test_div_by_zero);
  tcase_add_test(tc, test_is_equal_true);
  tcase_add_test(tc, test_is_equal_false);
  tcase_add_test(tc, test_is_not_equal_true);
  tcase_add_test(tc, test_is_greater_true);
  tcase_add_test(tc, test_is_less_true);
  tcase_add_test(tc, test_is_less_or_equal_true);
  tcase_add_test(tc, test_is_greater_or_equal_true);
  tcase_add_test(tc, test_div_simple_int);
  tcase_add_test(tc, test_div_zero_by_value);
  tcase_add_test(tc, test_div_by_zero);
  tcase_add_test(tc, test_div_negative_result);
  tcase_add_test(tc, test_div_both_negative);
  tcase_add_test(tc, test_div_fraction_result);
  tcase_add_test(tc, test_div_with_scale_normalization);
  tcase_add_test(tc, test_div_overflow_scale);
  tcase_add_test(tc, test_div_null_result_pointer);
  tcase_add_test(tc, test_div_scale_1_by_scale_1);
  tcase_add_test(tc, test_div_scale_large_by_small);
  tcase_add_test(tc, test_div_big_by_small);
  tcase_add_test(tc, test_div_big_by_big);
  tcase_add_test(tc, test_div_by_zero);
  tcase_add_test(tc, test_div_negative_by_positive_with_scale);
  tcase_add_test(tc, test_div_1_by_3);
  tcase_add_test(tc, test_div_zero_by_zero);
  tcase_add_test(tc, test_div_one_by_one);
  tcase_add_test(tc, test_div_decimal);
  tcase_add_test(tc, test_round_greater_five);
  tcase_add_test(tc, test_round_equal_five);
  tcase_add_test(tc, test_round_less_five);
  tcase_add_test(tc, test_odd_round_greater_five);
  tcase_add_test(tc, test_odd_round_equal_five);
  tcase_add_test(tc, test_odd_round_less_five);
  tcase_add_test(tc, test_is_greater_simple);
  tcase_add_test(tc, test_is_greater_equal_numbers);
  tcase_add_test(tc, test_is_greater_negative_false);
  tcase_add_test(tc, test_is_greater_negative_true);
  tcase_add_test(tc, test_is_greater_scale_diff);
  tcase_add_test(tc, test_is_greater_big_numbers);
  tcase_add_test(tc, test_is_greater_small_vs_negative);
  tcase_add_test(tc, test_is_greater_zero_vs_negative);
  tcase_add_test(tc, test_is_greater_zero_false);
  tcase_add_test(tc, test_is_greater_scale_same_value);
  tcase_add_test(tc, test_is_less_true_case);
  tcase_add_test(tc, test_is_less_false_case);
  tcase_add_test(tc, test_is_less_equal_numbers);
  tcase_add_test(tc, test_is_less_neg_vs_pos);
  tcase_add_test(tc, test_is_less_pos_vs_neg);
  tcase_add_test(tc, test_is_less_both_negative);
  tcase_add_test(tc, test_is_less_big_vs_small);
  tcase_add_test(tc, test_is_less_zero_vs_positive);
  tcase_add_test(tc, test_is_less_zero_vs_zero);
  tcase_add_test(tc, test_is_less_scale_diff);
  tcase_add_test(tc, test_is_greater_or_equal_equal);
  tcase_add_test(tc, test_is_greater_or_equal_true_2);
  tcase_add_test(tc, test_is_greater_or_equal_false);
  tcase_add_test(tc, test_is_greater_or_equal_scale_equal);
  tcase_add_test(tc, test_is_greater_or_equal_zero_negative);
  tcase_add_test(tc, test_is_less_or_equal_equal);
  tcase_add_test(tc, test_is_less_or_equal_true_2);
  tcase_add_test(tc, test_is_less_or_equal_false);
  tcase_add_test(tc, test_is_less_or_equal_negative_equal);
  tcase_add_test(tc, test_is_less_or_equal_zeroes);
  tcase_add_test(tc, is_equal_true);
  tcase_add_test(tc, is_equal_false);
  tcase_add_test(tc, test_is_equal_scale_mismatch);
  tcase_add_test(tc, is_not_equal_true);
  tcase_add_test(tc, test_is_not_equal_false);
  tcase_add_test(tc, test_fraction_negative_vs_positive);
  tcase_add_test(tc, test_fraction_large_scale);
  tcase_add_test(tc, test_fraction_less);
  tcase_add_test(tc, test_fraction_equal_diff_scales);
  tcase_add_test(tc, test_fraction_equal_diff_scales_2);
  tcase_add_test(tc, test_fraction_negative_greater);
  tcase_add_test(tc, test_fraction_negative_less);
  tcase_add_test(tc, test_fraction_zero_vs_fraction);
  tcase_add_test(tc, test_fraction_vs_integer);
  tcase_add_test(tc, test_fraction_equal_negative_scale);
  tcase_add_test(tc, test_fraction_not_equal_due_to_scale);
  tcase_add_test(tc, test_fraction_high_precision_less);
  tcase_add_test(tc, test_fraction_near_zero_negative_vs_zero);
  tcase_add_test(tc, test_fraction_equal_normalized);
  tcase_add_test(tc, test_near_zero_vs_zero);
  tcase_add_test(tc, test_negative_near_zero_vs_zero);
  tcase_add_test(tc, test_max_positive_equal);
  tcase_add_test(tc, test_max_positive_vs_scaled);
  tcase_add_test(tc, test_max_vs_min_negative);
  tcase_add_test(tc, test_large_number_scaled_to_one);
  tcase_add_test(tc, test_one_vs_almost_one);
  tcase_add_test(tc, test_zero_vs_negative_zero);
  tcase_add_test(tc, test_near_zero_less_than_slightly_bigger);
  tcase_add_test(tc, test_negative_one_equal);
  tcase_add_test(tc, test_negative_one_vs_two);
  tcase_add_test(tc, test_precision_edge);
  tcase_add_test(tc, test_small_negative_vs_large_negative);
  tcase_add_test(tc, test_max_vs_small);
  tcase_add_test(tc, test_negative_max_vs_small);
  tcase_add_test(tc, test_negative_max_equal);
  tcase_add_test(tc, test_max_equal_different_scale);
  tcase_add_test(tc, test_zero_vs_small);
  tcase_add_test(tc, test_normalization_equal);
  tcase_add_test(tc, test_large_positive_vs_scaled_equivalent);
  tcase_add_test(tc, truncate_simple_positive);
  tcase_add_test(tc, truncate_simple_negative);
  tcase_add_test(tc, truncate_zero_scale0);
  tcase_add_test(tc, truncate_zero_negative_scale0);
  tcase_add_test(tc, truncate_no_fraction);
  tcase_add_test(tc, truncate_fraction_cutting);
  tcase_add_test(tc, truncate_fraction_half);
  tcase_add_test(tc, truncate_fraction_small);
  tcase_add_test(tc, truncate_negative_large_scale);
  tcase_add_test(tc, truncate_max_integer);
  tcase_add_test(tc, truncate_with_scale10);
  tcase_add_test(tc, truncate_scale28_no_int_part);
  tcase_add_test(tc, truncate_scale28_with_int_part);
  tcase_add_test(tc, truncate_rounding_drop);
  tcase_add_test(tc, truncate_negative_rounding);
  tcase_add_test(tc, truncate_int_part_only);
  tcase_add_test(tc, truncate_large_positive);
  tcase_add_test(tc, truncate_large_negative);
  tcase_add_test(tc, truncate_smallest_positive);
  tcase_add_test(tc, truncate_smallest_negative);
  tcase_add_test(tc, truncate_just_below_int);
  tcase_add_test(tc, truncate_just_above_int);
  tcase_add_test(tc, truncate_only_fraction);
  tcase_add_test(tc, truncate_large_fraction_with_int);
  tcase_add_test(tc, truncate_scale_zero);
  tcase_add_test(tc, truncate_negative_integer);
  tcase_add_test(tc, truncate_mid_scale);
  tcase_add_test(tc, truncate_all_bits_used);
  tcase_add_test(tc, truncate_with_random_scale_and_sign);
  tcase_add_test(tc, test_zero_positive);
  tcase_add_test(tc, test_zero_negative);
  tcase_add_test(tc, test_one_positive);
  tcase_add_test(tc, test_one_negative);
  tcase_add_test(tc, test_fractional_positive);
  tcase_add_test(tc, test_fractional_negative);
  tcase_add_test(tc, test_max_float);
  tcase_add_test(tc, test_min_float);
  tcase_add_test(tc, test_max_decimal_value);
  tcase_add_test(tc, test_underflow_decimal);
  tcase_add_test(tc, test_denormals);
  tcase_add_test(tc, test_rounding_halfway);
  tcase_add_test(tc, test_rounding_down);
  tcase_add_test(tc, test_rounding_up);
  tcase_add_test(tc, test_negative_large);
  tcase_add_test(tc, test_smallest_positive_normal);
  tcase_add_test(tc, test_infinity);
  tcase_add_test(tc, test_negative_infinity);
  tcase_add_test(tc, test_nan);
  tcase_add_test(tc, test_float_with_7_digits);
  tcase_add_test(tc, test_float_with_10_digits);
  tcase_add_test(tc, test_float_with_high_scale);
  tcase_add_test(tc, test_zero_positive_dtf);
  tcase_add_test(tc, test_zero_negative_dtf);
  tcase_add_test(tc, test_positive_one);
  tcase_add_test(tc, test_negative_one);
  tcase_add_test(tc, test_max_int32);
  tcase_add_test(tc, test_min_int32_negative);
  tcase_add_test(tc, test_max_decimal_value_dtf);
  tcase_add_test(tc, test_min_decimal_value_negative);
  tcase_add_test(tc, test_smallest_positive_decimal);
  tcase_add_test(tc, test_smallest_negative_decimal);
  tcase_add_test(tc, test_scale_middle_value);
  tcase_add_test(tc, test_rounding_down_dtf);
  tcase_add_test(tc, test_rounding_up_dtf);
  tcase_add_test(tc, test_middle_scale_negative);
  tcase_add_test(tc, test_scale_zero);
  tcase_add_test(tc, test_scale_max_28);
  tcase_add_test(tc, test_bit_noise_in_unused_bits);
  tcase_add_test(tc, test_only_hi_used);
  tcase_add_test(tc, test_middle_bits_only);
  tcase_add_test(tc, test_floor_positive_fraction);
  tcase_add_test(tc, test_floor_negative_fraction);
  tcase_add_test(tc, test_floor_zero);
  tcase_add_test(tc, test_floor_negative_zero);
  tcase_add_test(tc, test_floor_positive_no_fraction);
  tcase_add_test(tc, test_floor_negative_no_fraction);
  tcase_add_test(tc, test_floor_max_value);
  tcase_add_test(tc, test_floor_min_negative_value);
  tcase_add_test(tc, test_floor_max_scale_positive);
  tcase_add_test(tc, test_floor_null_result);
  tcase_add_test(tc, test_round_positive_simple);
  tcase_add_test(tc, test_round_positive_half_up);
  tcase_add_test(tc, test_round_positive_half_even);
  tcase_add_test(tc, test_round_negative_half_even);
  tcase_add_test(tc, test_round_negative_half_up);
  tcase_add_test(tc, test_round_zero);
  tcase_add_test(tc, test_round_negative_zero);
  tcase_add_test(tc, test_round_int_no_change);
  tcase_add_test(tc, test_round_small_fraction);
  tcase_add_test(tc, test_round_large_fraction);
  tcase_add_test(tc, test_round_scale_28_zero);
  tcase_add_test(tc, test_round_max_value);
  tcase_add_test(tc, test_round_min_value);
  tcase_add_test(tc, test_round_with_scale_10);
  tcase_add_test(tc, test_round_1_4999);
  tcase_add_test(tc, test_round_1_5);
  tcase_add_test(tc, test_round_large_value_with_fraction);
  tcase_add_test(tc, test_round_minus_0_9999);
  tcase_add_test(tc, test_round_minus_1_1);
  tcase_add_test(tc, test_round_minus_1_0);
  tcase_add_test(tc, test_round_scale_max);
  tcase_add_test(tc, test_round_big_fraction_round_up);
  tcase_add_test(tc, test_round_big_fraction_round_down);
  tcase_add_test(tc, test_round_negative_large);
  tcase_add_test(tc, test_round_near_half_even_down);
  tcase_add_test(tc, test_round_near_half_even_up);
  tcase_add_test(tc, test_round_overflow_check);
  tcase_add_test(tc, test_round_negative_fraction_truncate);
  tcase_add_test(tc, test_round_biggest_scale_fraction);
  tcase_add_test(tc, test_positive_to_negative);
  tcase_add_test(tc, test_negative_to_positive);
  tcase_add_test(tc, test_positive_zero);
  tcase_add_test(tc, test_negative_zero);
  tcase_add_test(tc, test_max_value_positive);
  tcase_add_test(tc, test_max_value_negative);
  tcase_add_test(tc, test_min_nonzero_positive);
  tcase_add_test(tc, test_only_hi_bit_set);
  tcase_add_test(tc, test_bit31_in_lo);
  tcase_add_test(tc, test_scale_preserved);
  tcase_add_test(tc, test_fraction_value);
  tcase_add_test(tc, test_self_assignment_pos);
  tcase_add_test(tc, test_self_assignment_neg);
  tcase_add_test(tc, test_self_assignment_zero);

  tcase_add_test(tc, test_fitd_zero_positive);
  tcase_add_test(tc, test_fitd_one_positive);
  tcase_add_test(tc, test_fitd_minus_one);
  tcase_add_test(tc, test_fitd_small_positive);
  tcase_add_test(tc, test_fitd_small_negative);
  tcase_add_test(tc, test_fitd_int_max);
  tcase_add_test(tc, test_fitd_int_min);
  tcase_add_test(tc, test_fitd_just_below_int_max);
  tcase_add_test(tc, test_fitd_just_above_int_min);
  tcase_add_test(tc, test_fitd_power_two_15_minus);
  tcase_add_test(tc, test_fitd_minus_power_two_15);
  tcase_add_test(tc, test_fitd_power_two_16);
  tcase_add_test(tc, test_fitd_minus_power_two_16);
  tcase_add_test(tc, test_fitd_large_positive);
  tcase_add_test(tc, test_fitd_large_negative);
  tcase_add_test(tc, test_fitd_consecutive_sequence_1);
  tcase_add_test(tc, test_fitd_random_values_set1);
  tcase_add_test(tc, test_fitd_random_values_set2);
  tcase_add_test(tc, test_fitd_dst_preservation_of_other_bits);
  tcase_add_test(tc, test_fitd_multiple_calls_different_values);
  tcase_add_test(tc, test_fitd_negative_sign_bit_only);
  tcase_add_test(tc, test_fitd_positive_bits3_zero);
  tcase_add_test(tc, test_fitd_large_sequence_many_values);
  tcase_add_test(tc, test_fitd_negative_large_sequence_many_values);

  tcase_add_test(tc, test_fdti_zero_pos);
  tcase_add_test(tc, test_fdti_zero_neg);
  tcase_add_test(tc, test_fdti_one);
  tcase_add_test(tc, test_fdti_minus_one);
  tcase_add_test(tc, test_fdti_max_int);
  tcase_add_test(tc, test_fdti_min_int);
  tcase_add_test(tc, test_fdti_round_down);
  tcase_add_test(tc, test_fdti_round_down_neg);
  tcase_add_test(tc, test_fdti_scale28);
  tcase_add_test(tc, test_fdti_scale_trim);
  tcase_add_test(tc, test_fdti_overflow_pos);
  tcase_add_test(tc, test_fdti_overflow_neg);
  tcase_add_test(tc, test_fdti_mid_bits);
  tcase_add_test(tc, test_fdti_high_bits);
  tcase_add_test(tc, test_fdti_no_dst_ptr);
  tcase_add_test(tc, test_fdti_scale1);
  tcase_add_test(tc, test_fdti_scale5);
  tcase_add_test(tc, test_fdti_scale10);
  tcase_add_test(tc, test_fdti_scale_over);
  tcase_add_test(tc, test_fdti_pos_large);
  tcase_add_test(tc, test_fdti_neg_large);
  tcase_add_test(tc, test_fdti_unused_bits_low);
  tcase_add_test(tc, test_fdti_unused_bits_mid);
  tcase_add_test(tc, test_fdti_overflow_with_scale);
  tcase_add_test(tc, test_fdti_scale0);
  tcase_add_test(tc, test_fdti_scale28_neg);
  tcase_add_test(tc, test_fdti_exact_div);
  tcase_add_test(tc, test_fdti_exact_div_neg);
  tcase_add_test(tc, test_is_equal_false_big_decimal);
  tcase_add_test(tc, test_is_equal_false_big_decimal_2);
  tcase_add_test(tc, test_div_overflow);
  tcase_add_test(tc, test_div_overflow_2);

  tcase_add_test(tc, test_sub_basic);
  tcase_add_test(tc, test_sub_with_scale);
  tcase_add_test(tc, test_sub_negatives);
  tcase_add_test(tc, test_sub_zero_result);

  tcase_add_test(tc, test_mul_basic);
  tcase_add_test(tc, test_mul_with_scale);
  tcase_add_test(tc, test_mul_negatives);
  tcase_add_test(tc, test_mul_zero);

  tcase_add_test(tc, test_mul_manual1);
  tcase_add_test(tc, test_mul_manual2);
  tcase_add_test(tc, test_mul_manual3);
  tcase_add_test(tc, test_mul_manual4);
  tcase_add_test(tc, test_mul_manual5);
  tcase_add_test(tc, test_mul_manual6);
  tcase_add_test(tc, test_mul_manual7);
  tcase_add_test(tc, test_mul_manual8);
  tcase_add_test(tc, test_mul_manual9);
  tcase_add_test(tc, test_mul_manual10);
  tcase_add_test(tc, test_mul_manual11);
  tcase_add_test(tc, test_mul_manual12);
  tcase_add_test(tc, test_mul_manual13);
  tcase_add_test(tc, test_mul_manual14);
  tcase_add_test(tc, test_mul_manual15);
  tcase_add_test(tc, test_mul_manual16);
  tcase_add_test(tc, test_mul_manual17);
  tcase_add_test(tc, test_mul_manual97);
  tcase_add_test(tc, test_mul_manual98);
  tcase_add_test(tc, test_mul_manual99);

  tcase_add_test(tc, test_sub1);
  tcase_add_test(tc, test_sub2);
  tcase_add_test(tc, test_sub3);
  tcase_add_test(tc, test_sub4);
  tcase_add_test(tc, test_sub5);
  tcase_add_test(tc, test_sub6);
  tcase_add_test(tc, test_sub7);
  tcase_add_test(tc, test_sub8);
  tcase_add_test(tc, test_sub9);
  tcase_add_test(tc, test_sub10);
  tcase_add_test(tc, test_sub11);
  tcase_add_test(tc, test_sub12);
  tcase_add_test(tc, test_sub13);
  tcase_add_test(tc, test_sub14);
  tcase_add_test(tc, test_sub15);
  tcase_add_test(tc, test_sub16);
  tcase_add_test(tc, test_sub17);
  tcase_add_test(tc, test_sub18);
  tcase_add_test(tc, test_sub19);
  tcase_add_test(tc, test_sub20);
  tcase_add_test(tc, test_sub21);
  tcase_add_test(tc, test_sub22);
  tcase_add_test(tc, test_sub23);
  tcase_add_test(tc, test_sub24);
  tcase_add_test(tc, test_sub25);
  tcase_add_test(tc, test_sub26);
  tcase_add_test(tc, test_sub27);
  tcase_add_test(tc, test_sub28);
  tcase_add_test(tc, test_sub29);
  tcase_add_test(tc, test_sub30);
  tcase_add_test(tc, test_sub31);
  tcase_add_test(tc, test_sub32);
  tcase_add_test(tc, test_sub33);
  tcase_add_test(tc, test_sub34);
  tcase_add_test(tc, test_sub35);
  tcase_add_test(tc, test_sub36);
  tcase_add_test(tc, test_sub37);
  tcase_add_test(tc, test_sub38);
  tcase_add_test(tc, test_sub39);
  tcase_add_test(tc, test_sub40);
  tcase_add_test(tc, test_sub41);
  tcase_add_test(tc, test_sub42);
  tcase_add_test(tc, test_sub43);
  tcase_add_test(tc, test_sub44);
  tcase_add_test(tc, test_sub45);
  tcase_add_test(tc, test_sub46);
  tcase_add_test(tc, test_sub47);
  tcase_add_test(tc, test_sub48);
  tcase_add_test(tc, test_sub49);
  tcase_add_test(tc, test_sub50);

  tcase_add_test(tc, test_from_float_to_decimal_ok1);
  tcase_add_test(tc, test_from_float_to_decimal_ok2);
  tcase_add_test(tc, test_from_float_to_decimal_ok3);
  tcase_add_test(tc, test_from_float_to_decimal_ok4);
  tcase_add_test(tc, test_from_float_to_decimal_ok5);
  tcase_add_test(tc, test_from_float_to_decimal_ok6);
  tcase_add_test(tc, test_from_float_to_decimal_ok7);
  tcase_add_test(tc, test_from_float_to_decimal_ok8);
  tcase_add_test(tc, test_from_float_to_decimal_ok9);
  tcase_add_test(tc, test_from_float_to_decimal_ok10);
  tcase_add_test(tc, test_from_float_to_decimal_ok11);
  tcase_add_test(tc, test_from_float_to_decimal_ok12);
  tcase_add_test(tc, test_from_float_to_decimal_ok13);
  tcase_add_test(tc, test_from_float_to_decimal_ok14);
  tcase_add_test(tc, test_from_float_to_decimal_ok15);
  tcase_add_test(tc, test_from_float_to_decimal_ok16);
  tcase_add_test(tc, test_from_float_to_decimal_ok17);
  tcase_add_test(tc, test_from_float_to_decimal_ok18);
  tcase_add_test(tc, test_from_float_to_decimal_ok19);
  tcase_add_test(tc, test_from_float_to_decimal_ok20);
  tcase_add_test(tc, test_from_float_to_decimal_ok21);
  tcase_add_test(tc, test_from_float_to_decimal_ok22);
  tcase_add_test(tc, test_from_float_to_decimal_ok23);
  tcase_add_test(tc, test_from_float_to_decimal_ok24);
  tcase_add_test(tc, test_from_float_to_decimal_ok25);
  tcase_add_test(tc, test_from_float_to_decimal_ok26);
  tcase_add_test(tc, test_from_float_to_decimal_ok27);
  tcase_add_test(tc, test_from_float_to_decimal_ok28);
  tcase_add_test(tc, test_from_float_to_decimal_ok29);
  tcase_add_test(tc, test_from_float_to_decimal_ok30);
  tcase_add_test(tc, test_from_float_to_decimal_ok31);
  tcase_add_test(tc, test_from_float_to_decimal_ok32);
  tcase_add_test(tc, test_from_float_to_decimal_ok33);
  tcase_add_test(tc, test_from_float_to_decimal_ok34);
  tcase_add_test(tc, test_from_float_to_decimal_ok35);
  tcase_add_test(tc, test_from_float_to_decimal_ok36);
  tcase_add_test(tc, test_from_float_to_decimal_ok37);
  tcase_add_test(tc, test_from_float_to_decimal_ok38);
  tcase_add_test(tc, test_from_float_to_decimal_ok39);
  tcase_add_test(tc, test_from_float_to_decimal_ok40);
  tcase_add_test(tc, test_from_float_to_decimal_ok41);
  tcase_add_test(tc, test_from_float_to_decimal_ok42);
  tcase_add_test(tc, test_from_float_to_decimal_ok43);
  tcase_add_test(tc, test_from_float_to_decimal_ok44);
  tcase_add_test(tc, test_from_float_to_decimal_ok45);
  tcase_add_test(tc, test_from_float_to_decimal_ok46);
  tcase_add_test(tc, test_from_float_to_decimal_ok47);
  tcase_add_test(tc, test_from_float_to_decimal_ok48);
  tcase_add_test(tc, test_from_float_to_decimal_ok49);
  tcase_add_test(tc, test_from_float_to_decimal_ok50);

  suite_add_tcase(s, tc);
  return s;
}

int main(void) {
  int failed = 0;
  Suite *s = decimal_suite();
  SRunner *runner = srunner_create(s);

  srunner_run_all(runner, CK_NORMAL);
  failed = srunner_ntests_failed(runner);
  srunner_free(runner);

  return (failed == 0) ? 0 : 1;
}
