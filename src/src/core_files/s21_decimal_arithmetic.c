#include <math.h>
#include <stdlib.h>

#include "../../s21_decimal.h"
#include "../include/s21_decimal_comparison_helpers.h"
#include "../include/s21_decimal_debug.h"
#include "../include/s21_decimal_long.h"
#include "../include/s21_decimal_support.h"

int s21_add(s21_decimal value_1, s21_decimal value_2, s21_decimal *result) {
  pointer_result_test(4, result);

  s21_clear_decimal(result);

  s21_long_decimal lval_1 = {0};
  s21_long_decimal lval_2 = {0};
  s21_long_decimal lres = {0};

  // Convert s21_decimal to s21_long_decimal for extended precision arithmetic
  s21_create_long_from_decimal(value_1, &lval_1);
  s21_create_long_from_decimal(value_2, &lval_2);

  // Normalize scales to perform arithmetic on numbers with the same scale
  int res_scale = s21_process_scale(&lval_1, &lval_2, &lres);
  if (res_scale) {
    return res_scale;  // Handle overflow during scale normalization
  }

  int sign1 = s21_get_sign(lval_1.bits[8]);
  int sign2 = s21_get_sign(lval_2.bits[8]);

  // Perform addition or subtraction based on signs
  if (sign1 == sign2) {
    s21_add_with_carry(lval_1, lval_2, &lres, sign1);
  } else {
    s21_signed_subtract_abs(lval_1, lval_2, &lres, sign1, sign2);
  }

  // Convert the s21_long_decimal result back to s21_decimal with rounding
  int res = s21_long_decimal_to_decimal_with_bankround(
      &lres, result, s21_get_scale(lres.bits[8]), s21_get_sign(lres.bits[8]));

  if (res) {
    return res;  // Handle overflow during conversion
  }

  // Normalize the result's scale
  s21_normalize_scale(result);

  return 0;
}

int s21_sub(s21_decimal value_1, s21_decimal value_2, s21_decimal *result) {
  // Invert the sign of the second value and perform addition
  value_2.bits[3] ^= (1 << 31);
  return s21_add(value_1, value_2, result);
}

int s21_mul(s21_decimal value_1, s21_decimal value_2, s21_decimal *result) {
  pointer_result_test(4, result);
  s21_clear_decimal(result);

  // Calculate the resulting scale by adding the scales of the two operands
  int scale = s21_get_scale(value_1.bits[3]) + s21_get_scale(value_2.bits[3]);

  s21_long_decimal lval1 = {0};
  s21_create_long_from_decimal(value_1, &lval1);
  // Clear the scale and sign from the long decimal for multiplication
  lval1.bits[8] = 0;

  s21_long_decimal lval2 = {0};
  s21_create_long_from_decimal(value_2, &lval2);
  // Clear the scale and sign from the long decimal for multiplication
  lval2.bits[8] = 0;

  s21_long_decimal lres = {0};

  // Iterate over each bit of the multiplier
  for (int i = 0; i < 256; i++) {
    // If current bit in lval2 is set, add lval1 to result
    if (s21_get_bit_from_long_decimal(&lval2, i) == 1) {
      // If addition overflows, return error code
      if (s21_add_with_carry(lres, lval1, &lres, 0)) {
        return 1;
      }
    }

    // Shift lval1 left by 1 bit to align with next multiplier bit
    s21_shift_left_with_carry(lval1.bits, 8);
  }

  // Set the new scale and sign
  s21_set_scale(&lres.bits[8], scale);
  int sign1 = s21_get_sign(value_1.bits[3]);
  int sign2 = s21_get_sign(value_2.bits[3]);
  s21_set_sign(&lres.bits[8], sign1 ^ sign2);

  // Convert the s21_long_decimal result back to s21_decimal with rounding
  int res = s21_long_decimal_to_decimal_with_bankround(
      &lres, result, s21_get_scale(lres.bits[8]), s21_get_sign(lres.bits[8]));

  if (res) {
    return res;
  }

  // Normalize the result's scale
  s21_normalize_scale(result);

  s21_decimal zero = {0};

  if (s21_is_not_equal(value_1, zero) && s21_is_not_equal(value_2, zero) &&
      s21_is_equal(*result, zero)) {
    return 2;
  }

  return 0;
}

int s21_div(s21_decimal value_1, s21_decimal value_2, s21_decimal *result) {
  pointer_result_test(4, result);

  s21_clear_decimal(result);
  // Check for division by zero
  if ((value_2.bits[0] | value_2.bits[1] | value_2.bits[2]) == 0) {
    return 3;
  }

  s21_long_decimal lval1 = {0};
  s21_create_long_from_decimal(value_1, &lval1);
  lval1.bits[8] = 0;  // Clear scale and sign

  s21_long_decimal lval2 = {0};
  s21_create_long_from_decimal(value_2, &lval2);
  lval2.bits[8] = 0;  // Clear scale and sign

  // This line seems to be a mistake, as it flips the sign bit for the divisor.
  // It is likely intended to be part of a two's complement for subtraction.
  lval2.bits[8] ^= (1 << 31);

  s21_long_decimal remainder = {0};
  s21_long_decimal quotient = {0};

  // Perform binary long division
  for (int i = 95; i >= 0; i--) {
    s21_shift_left_with_carry(remainder.bits, 8);
    remainder.bits[0] |= s21_get_bit_from_long_decimal(&lval1, i);

    // Check if the remainder is greater than or equal to the divisor
    if (s21_is_greater_or_equal_mantissa(remainder.bits, lval2.bits, 7)) {
      // Subtract the divisor from the remainder
      s21_signed_subtract_abs(remainder, lval2, &remainder, 0, 1);
      // Set the corresponding bit in the quotient
      s21_set_bit_to_long_decimal(&quotient, i);
    }
  }

  // Adjust scale and handle the fractional part
  int scale = s21_get_scale(value_1.bits[3]) - s21_get_scale(value_2.bits[3]);
  while ((remainder.bits[0] || remainder.bits[1] || remainder.bits[2]) &&
         scale < 28) {
    s21_multiply_long_by_10(&remainder);
    int digit = 0;

    while (s21_is_greater_or_equal_mantissa(remainder.bits, lval2.bits, 7)) {
      s21_signed_subtract_abs(remainder, lval2, &remainder, 0, 1);
      digit++;
    }

    s21_multiply_long_by_10(&quotient);
    quotient.bits[0] += digit;
    scale++;
  }

  // If the scale is negative, adjust it and the quotient
  if (scale < 0) {
    scale *= -1;
    if (s21_multiply_long_by_10_x_times(scale, &quotient)) {
      return 1;  // Overflow
    }
    scale = 0;
  }

  int sign1 = s21_get_sign(value_1.bits[3]);
  int sign2 = s21_get_sign(value_2.bits[3]);
  int sign = sign1 ^ sign2;

  // Convert the s21_long_decimal result back to s21_decimal with rounding
  int res = s21_long_decimal_to_decimal_with_bankround(&quotient, result, scale,
                                                       sign);

  if (res) {
    return res;
  }

  // Normalize the result's scale
  s21_normalize_scale(result);

  return 0;
}
