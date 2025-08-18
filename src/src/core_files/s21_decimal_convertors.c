#include <math.h>

#include "../../s21_decimal.h"
#include "../include/s21_decimal_comparison_helpers.h"
#include "../include/s21_decimal_debug.h"
#include "../include/s21_decimal_support.h"

#define MAX_DECIMAL 79228162514264337593543950335.0f
#define MIN_DECIMAL_POSITIVE 1e-28

int s21_from_decimal_to_int(s21_decimal src, int *dest) {
  pointer_result_test(1, dest);
  int flag = 0;
  int sign = 0;
  int scale =
      s21_get_scale(src.bits[3]);  // Extract scale (number of decimal places)

  s21_decimal check = {.bits[0] = 0x7FFFFFFF,
                       .bits[1] = 0,
                       .bits[2] = 0,
                       .bits[3] = 0};  // Max positive int value for comparison

  if (scale > 0) {
    s21_truncate(src, &src);
  }  // Remove fractional part before conversion

  if (s21_is_greater_or_equal_mantissa(check.bits, src.bits, 2)) {
    sign = (src.bits[3] >> 31) & 1 ? -1 : 1;
    *dest = src.bits[0] * sign;
  } else {
    flag = 1;
  }  // Overflow or too big for int

  return flag;
}

int s21_from_int_to_decimal(int src, s21_decimal *dest) {
  pointer_result_test(1, dest);

  s21_clear_decimal(dest);

  if (src < 0) {
    dest->bits[3] |= (1U << 31);  // Set sign bit (highest bit)
    src *= -1;
  }

  dest->bits[0] = src;  // Store absolute value in lowest bits

  return 0;
}

int s21_from_float_to_decimal(float src, s21_decimal *dst) {
  pointer_result_test(1, dst);
  s21_decimal tmp = {0};
  char buf[100] = {0};

  s21_clear_decimal(dst);

  if (s21_is_inf(src) || s21_is_nan(src)) {
    return 1;
  }  // Can't convert NaN or infinity

  float abs_src = fabsf(src);

  // Reject values too small (non-zero) or too large for decimal representation
  if ((abs_src < MIN_DECIMAL_POSITIVE && abs_src != 0.0f) ||
      abs_src > MAX_DECIMAL) {
    return 1;  // Overflow or underflow for s21_decimal
  }

  // Convert float to string, remove decimal point, count scale (digits after
  // decimal)
  int scale = 0;
  int mantissa = 0;
  sprintf(buf, "%.6E", abs_src);
  s21_remove_char(buf, '.');
  sscanf(buf, "%dE%d", &mantissa, &scale);

  if (scale <= -23) {
    scale += 28;
    sprintf(buf, "%.*E", scale, abs_src);
    s21_remove_char(buf, '.');
    sscanf(buf, "%dE%d", &mantissa, &scale);
  }

  if ((scale -= 6) < -28) {
    scale = -28;
  }

  int sign = signbit(src);

  s21_from_int_to_decimal(mantissa, &tmp);

  if (scale > 0) {
    s21_multiply_long_by_10_x_times(abs(scale), (s21_long_decimal *)&tmp);
  } else {
    s21_set_scale(&tmp.bits[3], abs(scale));
  }

  s21_set_sign(&tmp.bits[3], sign);

  for (int i = 0; i <= 3; i++) {
    dst->bits[i] = tmp.bits[i];
  }

  return 0;
}

int s21_from_decimal_to_float(s21_decimal src, float *dst) {
  pointer_result_test(1, dst);
  *dst = 0.0;
  double tmp = 0.0;
  int sign = s21_get_sign(src.bits[3]);
  int scale = s21_get_scale(src.bits[3]);

  // Sum powers of two for each bit set in the 96-bit mantissa
  for (int i = 0; i < 96; i++) {
    if (s21_get_bit_from_long_decimal((s21_long_decimal *)&src, i)) {
      tmp += pow(2.0, i);
    }
  }

  double scale_pow_ten = pow(10.0, scale);
  tmp /= scale_pow_ten;  // Apply decimal scale division

  if (sign == 1) {
    tmp *= -1.0;
  }  // Apply sign

  *dst = (float)tmp;  // Cast down to float with potential precision loss

  return 0;
}
