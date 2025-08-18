#include "../../s21_decimal.h"
#include "../include/s21_decimal_comparison_helpers.h"
#include "../include/s21_decimal_debug.h"
#include "../include/s21_decimal_support.h"

int s21_is_equal(s21_decimal value_1, s21_decimal value_2) {
  // Special case: if both values are zero, they are equal regardless of
  // sign/scale.
  if (value_1.bits[0] == 0 && value_1.bits[1] == 0 && value_1.bits[2] == 0 &&
      value_2.bits[0] == 0 && value_2.bits[1] == 0 && value_2.bits[2] == 0) {
    return 1;
  }

  // Normalize scales and compare signs. If they differ after normalization,
  // values are not equal.
  int par = s21_comparison_of_parameters(&value_1, &value_2);
  if (par != -1) {
    return 0;
  }

  // Compare the mantissa bits directly.
  for (int i = 0; i < 3; i++) {
    if (value_1.bits[i] != value_2.bits[i]) {
      return 0;
    }
  }
  return 1;
}

int s21_is_not_equal(s21_decimal value_1, s21_decimal value_2) {
  return !s21_is_equal(value_1, value_2);
}

// Forward declaration of the helper function for internal use
inline static int is_greater_dec(s21_decimal *value_1, s21_decimal *value_2);

int s21_is_greater(s21_decimal value_1, s21_decimal value_2) {
  // Normalize scales and handle sign differences.
  int par = s21_comparison_of_parameters(&value_1, &value_2);
  if (par != -1) {
    return par;
  }

  // Compare mantissas based on sign. If both are negative, the "smaller"
  // mantissa corresponds to the greater value.
  return s21_get_sign(value_1.bits[3]) ? !is_greater_dec(&value_1, &value_2)
                                       : is_greater_dec(&value_1, &value_2);
}

int s21_is_less(s21_decimal value_1, s21_decimal value_2) {
  // This is the logical inverse of s21_is_greater, but with swapped operands.
  // e.g., is_less(a, b) is the same as is_greater(b, a).
  return s21_is_greater(value_2, value_1);
}

int s21_is_greater_or_equal(s21_decimal value_1, s21_decimal value_2) {
  return (s21_is_equal(value_1, value_2)) || (s21_is_greater(value_1, value_2));
}

int s21_is_less_or_equal(s21_decimal value_1, s21_decimal value_2) {
  // This is the logical inverse of s21_is_greater_or_equal, but with swapped
  // operands. e.g., is_less_or_equal(a, b) is the same as
  // is_greater_or_equal(b, a).
  return s21_is_greater_or_equal(value_2, value_1);
}

inline static int is_greater_dec(s21_decimal *value_1, s21_decimal *value_2) {
  for (int i = 2; i >= 0; i--) {
    if ((unsigned)value_1->bits[i] > (unsigned)value_2->bits[i]) {
      return 1;
    }
    if ((unsigned)value_1->bits[i] < (unsigned)value_2->bits[i]) {
      return 0;
    }
  }
  return 0;
}
