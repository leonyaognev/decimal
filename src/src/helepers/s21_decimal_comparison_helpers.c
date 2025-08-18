#include "../include/s21_decimal_debug.h"
#include "../include/s21_decimal_long.h"
#include "../include/s21_decimal_support.h"

int s21_comparison_of_parameters(s21_decimal *value_1, s21_decimal *value_2) {
  // Extract signs and scales (exponents) from both decimal numbers
  int sign1 = s21_get_sign(value_1->bits[3]);
  int sign2 = s21_get_sign(value_2->bits[3]);
  int scale1 = s21_get_scale(value_1->bits[3]);
  int scale2 = s21_get_scale(value_2->bits[3]);

  // If signs differ, return 0 or 1 based on which is negative (sign1 ? 0 : 1)
  if (sign1 != sign2) {
    return sign1 ? 0 : 1;
  }

  // If scales differ, try to normalize by multiplying the number with smaller
  // scale by 10^(difference in scales)
  if (scale1 > scale2) {
    // Multiply value_2 by 10^(scale1 - scale2),
    // if multiplication overflows, return 1 or 0 depending on the sign
    if (s21_multiply_by_10_x_times(scale1 - scale2, value_2)) {
      return sign1 ? 1 : 0;
    }
  } else if (scale2 > scale1) {
    // Similarly, multiply value_1 by 10^(scale2 - scale1)
    if (s21_multiply_by_10_x_times(scale2 - scale1, value_1)) {
      return sign1 ? 0 : 1;
    }
  }

  // If scales are equal and signs are equal, return -1 to indicate
  // that further mantissa comparison is needed
  return -1;
}

int s21_is_greater_or_equal_mantissa(int *bits1, int *bits2, int len_dec) {
  // Compare mantissa bits starting from the most significant bit (len_dec)
  for (int i = len_dec; i >= 0; i--) {
    // If first mantissa bit is greater, return 1 (greater or equal)
    if ((unsigned int)bits1[i] > (unsigned int)bits2[i]) {
      return 1;
    }

    // If first mantissa bit is smaller, return 0 (not greater or equal)
    if ((unsigned int)bits1[i] < (unsigned int)bits2[i]) {
      return 0;
    }
  }
  // If all bits are equal, mantissas are equal, return 1 (greater or equal)
  return 1;
}
