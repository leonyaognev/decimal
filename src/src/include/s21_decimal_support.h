#pragma once

#include "../../s21_decimal.h"

#define pointer_result_test(error_code, res) \
  if (!res) {                                \
    return error_code;                       \
  }

/**
 * @brief Helper union for interpreting a float as its raw 32-bit integer
 * representation.
 *
 * This allows direct access to the IEEE 754 binary layout of a float:
 * - Sign bit:        bit 31
 * - Exponent (scale): bits 30–23
 * - Fraction (mantissa): bits 22–0
 */
typedef union {
  float val_f;           /**< Float value representation. */
  unsigned int val_uint; /**< Raw 32-bit integer representation of the float. */
} float_int_conv;

//
// Support functions for s21_decimal
//

/**
 * @brief Gets the scale from the control bits.
 *
 * @param bits The control bits (the last int of s21_decimal).
 * @return The scale value.
 */
int s21_get_scale(int bits);

/**
 * @brief Sets the scale in the control bits.
 *
 * @param bits Pointer to the control bits.
 * @param scale The scale value to set.
 */
void s21_set_scale(int *bits, int scale);

/**
 * @brief Gets the sign from the control bits.
 *
 * @param bits The control bits.
 * @return The sign value (0 for positive, 1 for negative).
 */
int s21_get_sign(int bits);

/**
 * @brief Sets the sign in the control bits.
 *
 * @param bits Pointer to the control bits.
 * @param sign The sign value to set (0 for positive, 1 for negative).
 */
void s21_set_sign(int *bits, int sign);

/**
 * @brief Multiplies an s21_decimal by 10.
 *
 * @param d Pointer to the s21_decimal.
 * @return The carry bit.
 */
int s21_multiply_by_10(s21_decimal *d);

/**
 * @brief Multiplies an s21_decimal by 10 for a specified number of times.
 *
 * @param scale The number of times to multiply.
 * @param val Pointer to the s21_decimal.
 * @return The carry bit.
 */
int s21_multiply_by_10_x_times(int scale, s21_decimal *val);

/**
 * @brief Divides an s21_decimal by 10.
 *
 * @param d Pointer to the s21_decimal.
 * @return The remainder of the division.
 */
int s21_divide_by_10(s21_decimal *d);

/**
 * @brief Normalizes the scale of an s21_decimal by dividing by 10 if possible.
 *
 * @param dec Pointer to the s21_decimal.
 */
void s21_normalize_scale(s21_decimal *dec);

/**
 * @brief Clears all bits of an s21_decimal.
 *
 * @param result Pointer to the s21_decimal to clear.
 */
void s21_clear_decimal(s21_decimal *result);

/**
 * @brief Extracts the exponent (scale) from a float value's binary
 * representation.
 *
 * @param a The float value.
 * @return The exponent (8-bit value).
 */
unsigned char s21_get_scale_from_float(float a);

/**
 * @brief Extracts the fraction (mantissa) from a float value's binary
 * representation.
 *
 * @param a The float value.
 * @return The mantissa bits (23-bit value).
 */
unsigned int s21_get_fraction_from_float(float a);

/**
 * @brief Checks if the float value is positive or negative infinity.
 *
 * @param a The float value.
 * @return 1 if the value is infinity, 0 otherwise.
 */
int s21_is_inf(float a);

/**
 * @brief Checks if the float value is NaN (Not a Number).
 *
 * @param a The float value.
 * @return 1 if the value is NaN, 0 otherwise.
 */
int s21_is_nan(float a);

/**
 * @brief Removes all occurrences of a specific character from a string.
 *
 * @param str Pointer to the string to modify.
 * @param ch The character to remove.
 * @return The length of the resulting string (excluding null terminator), or -1
 * if str is NULL.
 */
int s21_remove_char(char *str, char ch);
