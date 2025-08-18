#pragma once

#include "../../s21_decimal.h"
#include "s21_decimal_long.h"

/**
 * @brief Compares two s21_decimal values after scaling them.
 *
 * @param value_1 Pointer to the first s21_decimal.
 * @param value_2 Pointer to the second s21_decimal.
 * @return 1 if value_1 > value_2, 0 if value_1 < value_2, -1 if they are equal
 * or signs differ.
 */
int s21_comparison_of_parameters(s21_decimal *value_1, s21_decimal *value_2);

/**
 * @brief Checks if one decimal is greater than or equal to another.
 *
 * @param bits1 Pointer to the bits of the first decimal.
 * @param bits2 Pointer to the bits of the second decimal.
 * @param len_dec The number of integer parts to compare.
 * @return 1 if bits1 >= bits2, 0 otherwise.
 */
int s21_is_greater_or_equal_mantissa(int *bits1, int *bits2, int len_dec);
