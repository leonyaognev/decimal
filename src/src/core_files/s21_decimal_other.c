#include "../../s21_decimal.h"
#include "../include/s21_decimal_comparison_helpers.h"
#include "../include/s21_decimal_debug.h"
#include "../include/s21_decimal_long.h"
#include "../include/s21_decimal_support.h"

int s21_negate(s21_decimal value, s21_decimal *result) {
  pointer_result_test(1, result);

  s21_clear_decimal(result);

  // Copy all bits from the source value to the result.
  for (int i = 0; i <= 3; i++) {
    result->bits[i] = value.bits[i];
  }

  // Invert the sign bit (bit 31) using XOR to negate the value.
  result->bits[3] ^= (1U << 31);

  return 0;
}

int s21_truncate(s21_decimal value, s21_decimal *result) {
  pointer_result_test(1, result);

  s21_clear_decimal(result);

  int scale = s21_get_scale(value.bits[3]);
  s21_decimal temp = value;

  // Repeatedly divide by 10 to remove all fractional digits.
  while (scale > 0) {
    s21_divide_by_10(&temp);
    scale--;
  }

  // Set the new scale to 0 (integer).
  s21_set_scale(&temp.bits[3], scale);

  // Copy the final truncated value to the result.
  result->bits[0] = temp.bits[0];
  result->bits[1] = temp.bits[1];
  result->bits[2] = temp.bits[2];
  result->bits[3] = temp.bits[3];

  return 0;
}

int s21_floor(s21_decimal value, s21_decimal *result) {
  pointer_result_test(1, result);

  s21_clear_decimal(result);

  int sign = s21_get_sign(value.bits[3]);

  s21_decimal fraction = {0};
  s21_decimal truncated = {0};
  s21_decimal one = {.bits[0] = 1};  // Helper for incrementing
  s21_decimal zero = {0};
  s21_decimal tmp = {0};

  // Work with a sign-less copy for truncation.
  for (int i = 0; i <= 3; i++) {
    tmp.bits[i] = value.bits[i];
  }
  s21_set_sign(tmp.bits + 3, 0);

  // Get the integer and fractional parts.
  s21_truncate(tmp, &truncated);
  s21_sub(tmp, truncated, &fraction);

  // If the number is negative with a fraction, subtract 1 to round down.
  if (sign == 1 && s21_is_greater(fraction, zero)) {
    s21_add(truncated, one, &truncated);
  }

  // Restore the original sign and copy to result.
  s21_set_sign(&truncated.bits[3], sign);
  for (int i = 0; i <= 3; i++) {
    result->bits[i] = truncated.bits[i];
  }

  return 0;
}

int s21_round(s21_decimal value, s21_decimal *result) {
  pointer_result_test(1, result);

  s21_clear_decimal(result);

  unsigned long long rem = 0;
  unsigned long long rem_sum = 0;
  int sign = s21_get_sign(value.bits[3]);
  int scale = s21_get_scale(value.bits[3]);

  // Temporarily make the value a positive integer.
  value.bits[3] = 0;

  // Remove fractional part by dividing by 10.
  while (scale) {
    rem = 0;
    // Perform 96-bit division by 10.
    for (int i = 2; i >= 0; --i) {
      unsigned long long part =
          ((unsigned long long)rem << 32) | (unsigned int)value.bits[i];
      value.bits[i] = part / 10;
      rem = part % 10;
    }
    rem_sum += rem % 10;
    scale--;
  }
  // After loop, `rem` is the first fractional digit.

  // Banker's rounding: round half to even.
  // Round up if fraction > 0.5, or if fraction is 0.5 and integer is odd.
  if ((rem >= 5 && rem_sum > 5) || ((rem == 5 && (value.bits[0] & 1)))) {
    s21_decimal one = {0};
    one.bits[0] = 1;
    s21_add(value, one, &value);
  }

  // Restore original sign and assign to result.
  s21_set_sign(&value.bits[3], sign);
  *result = value;

  return 0;
}
