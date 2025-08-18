#pragma once

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  int bits[4];
} s21_decimal;

/*
 *
 * Converters and parsers
 * 
 */

/**
 * @brief Converts an integer value to an s21_decimal.
 *
 * @param src The integer value to convert.
 * @param dst Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on conversion error.
 */
int s21_from_int_to_decimal(int src, s21_decimal *dst);

/**
 * @brief Converts a float value to an s21_decimal.
 *
 * @param src The float value to convert.
 * @param dst Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on conversion error.
 */
int s21_from_float_to_decimal(float src, s21_decimal *dst);

/**
 * @brief Converts an s21_decimal to an integer value.
 *
 * @param src The s21_decimal to convert.
 * @param dst Pointer to the integer where the result will be stored.
 * @return 0 on success, 1 on conversion error.
 */
int s21_from_decimal_to_int(s21_decimal src, int *dst);

/**
 * @brief Converts an s21_decimal to a float value.
 *
 * @param src The s21_decimal to convert.
 * @param dst Pointer to the float where the result will be stored.
 * @return 0 on success, 1 on conversion error.
 */
int s21_from_decimal_to_float(s21_decimal src, float *dst);

/*
 *
 * Arithmetic operators
 * 
 */

/**
 * @brief Adds two s21_decimal values.
 *
 * @param value_1 The first s21_decimal value.
 * @param value_2 The second s21_decimal value.
 * @param result Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on positive infinity, 2 on negative infinity, 3 on
 * division by zero.
 */
int s21_add(s21_decimal value_1, s21_decimal value_2, s21_decimal *result);

/**
 * @brief Subtracts one s21_decimal value from another.
 *
 * @param value_1 The first s21_decimal value.
 * @param value_2 The s21_decimal value to subtract.
 * @param result Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on positive infinity, 2 on negative infinity, 3 on
 * division by zero.
 */
int s21_sub(s21_decimal value_1, s21_decimal value_2, s21_decimal *result);

/**
 * @brief Multiplies two s21_decimal values.
 *
 * @param value_1 The first s21_decimal value.
 * @param value_2 The second s21_decimal value.
 * @param result Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on positive infinity, 2 on negative infinity, 3 on
 * division by zero.
 */
int s21_mul(s21_decimal value_1, s21_decimal value_2, s21_decimal *result);

/**
 * @brief Divides one s21_decimal value by another.
 *
 * @param value_1 The first s21_decimal value (numerator).
 * @param value_2 The s21_decimal value (denominator).
 * @param result Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on positive infinity, 2 on negative infinity, 3 on
 * division by zero.
 */
int s21_div(s21_decimal value_1, s21_decimal value_2, s21_decimal *result);

/*
 *
 * Compare functions
 *
 */

/**
 * @brief Checks if two s21_decimal values are equal.
 *
 * @param value_1 The first s21_decimal.
 * @param value_2 The second s21_decimal.
 * @return 1 if equal, 0 otherwise.
 */
int s21_is_equal(s21_decimal value_1, s21_decimal value_2);

/**
 * @brief Checks if two s21_decimal values are not equal.
 *
 * @param value_1 The first s21_decimal.
 * @param value_2 The second s21_decimal.
 * @return 1 if not equal, 0 otherwise.
 */
int s21_is_not_equal(s21_decimal value_1, s21_decimal value_2);

/**
 * @brief Checks if the first s21_decimal value is greater than the second.
 *
 * @param value_1 The first s21_decimal.
 * @param value_2 The second s21_decimal.
 * @return 1 if value_1 > value_2, 0 otherwise.
 */
int s21_is_greater(s21_decimal value_1, s21_decimal value_2);

/**
 * @brief Checks if the first s21_decimal value is greater than or equal to the
 * second.
 *
 * @param value_1 The first s21_decimal.
 * @param value_2 The second s21_decimal.
 * @return 1 if value_1 >= value_2, 0 otherwise.
 */
int s21_is_greater_or_equal(s21_decimal value_1, s21_decimal value_2);

/**
 * @brief Checks if the first s21_decimal value is less than the second.
 *
 * @param value_1 The first s21_decimal.
 * @param value_2 The second s21_decimal.
 * @return 1 if value_1 < value_2, 0 otherwise.
 */
int s21_is_less(s21_decimal value_1, s21_decimal value_2);

/**
 * @brief Checks if the first s21_decimal value is less than or equal to the
 * second.
 *
 * @param value_1 The first s21_decimal.
 * @param value_2 The second s21_decimal.
 * @return 1 if value_1 <= value_2, 0 otherwise.
 */
int s21_is_less_or_equal(s21_decimal value_1, s21_decimal value_2);

/*
 *
 * Other functions
 *
 */

/**
 * @brief Rounds a specified s21_decimal number to the closest integer toward
 * negative infinity.
 *
 * @param value The s21_decimal value to round.
 * @param result Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on calculation error.
 */
int s21_floor(s21_decimal value, s21_decimal *result);

/**
 * @brief Rounds a decimal value to the nearest integer.
 *
 * @param value The s21_decimal value to round.
 * @param result Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on calculation error.
 */
int s21_round(s21_decimal value, s21_decimal *result);

/**
 * @brief Returns the integral digits of the specified Decimal; any fractional
 * digits are discarded.
 *
 * @param value The s21_decimal value to truncate.
 * @param result Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on calculation error.
 */
int s21_truncate(s21_decimal value, s21_decimal *result);

/**
 * @brief Returns the result of multiplying the specified Decimal value by
 * negative one.
 *
 * @param value The s21_decimal value to negate.
 * @param result Pointer to the s21_decimal where the result will be stored.
 * @return 0 on success, 1 on calculation error.
 */
int s21_negate(s21_decimal value, s21_decimal *result);
