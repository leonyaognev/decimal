#pragma once

#include "../../s21_decimal.h"

// Extended s21_decimal with 9 integer parts
typedef struct {
  int bits[9];
} s21_long_decimal;

//
// Support functions for s21_long_decimal
//

/**
 * @brief Multiplies an s21_long_decimal by 10.
 *
 * @param d Pointer to the s21_long_decimal.
 * @return The carry bit.
 */
int s21_multiply_long_by_10(s21_long_decimal *d);

/**
 * @brief Multiplies an s21_long_decimal by 10 for a specified number of times.
 *
 * @param scale The number of times to multiply.
 * @param val Pointer to the s21_long_decimal.
 * @return The carry bit.
 */
int s21_multiply_long_by_10_x_times(int scale, s21_long_decimal *val);

/**
 * @brief Normalizes scales for two s21_long_decimal values.
 *
 * @param value_1 Pointer to the first s21_long_decimal.
 * @param value_2 Pointer to the second s21_long_decimal.
 * @param result Pointer to the result s21_long_decimal where the new scale is
 * stored.
 * @return 1 if overflow occurs during multiplication, 0 otherwise.
 */
int s21_process_scale(s21_long_decimal *value_1, s21_long_decimal *value_2,
                      s21_long_decimal *result);

/**
 * @brief Performs a left bit shift with carry.
 *
 * @param arr Pointer to the array of bits.
 * @param len_dec The length of the array.
 * @return The carry bit.
 */
int s21_shift_left_with_carry(int *arr, int len_dec);

/**
 * @brief Gets a specific bit from an s21_long_decimal.
 *
 * @param dec Pointer to the s21_long_decimal.
 * @param bit The bit index to get.
 * @return The value of the bit (0 or 1).
 */
int s21_get_bit_from_long_decimal(s21_long_decimal *dec, int bit);

/**
 * @brief Sets a specific bit in an s21_long_decimal.
 *
 * @param dec Pointer to the s21_long_decimal.
 * @param bit The bit index to set.
 */
void s21_set_bit_to_long_decimal(s21_long_decimal *dec, int bit);

/**
 * @brief Converts an s21_decimal to an s21_long_decimal.
 *
 * @param dec The s21_decimal to convert.
 * @param long_dec Pointer to the s21_long_decimal where the result will be
 * stored.
 */
void s21_create_long_from_decimal(s21_decimal dec, s21_long_decimal *long_dec);

/**
 * @brief Converts an s21_long_decimal back to an s21_decimal with banker's
 * rounding.
 *
 * @param src Pointer to the source s21_long_decimal.
 * @param dst Pointer to the destination s21_decimal.
 * @param scale The final scale.
 * @param sign The sign.
 * @return 0 on success, 1 on positive infinity, 2 on negative infinity.
 */
int s21_long_decimal_to_decimal_with_bankround(const s21_long_decimal *src,
                                               s21_decimal *dst, int scale,
                                               int sign);

/**
 * @brief Performs two's complement on an s21_long_decimal.
 *
 * @param d Pointer to the s21_long_decimal.
 */
void s21_additional_code_long(s21_long_decimal *d);

/**
 * @brief Performs signed subtraction on two s21_long_decimal values.
 *
 * @param value_1 The first s21_long_decimal.
 * @param value_2 The second s21_long_decimal.
 * @param result Pointer to the result.
 * @param sign1 Sign of the first value.
 * @param sign2 Sign of the second value.
 * @return The carry bit.
 */
int s21_signed_subtract_abs(s21_long_decimal value_1, s21_long_decimal value_2,
                            s21_long_decimal *result, int sign1, int sign2);

/**
 * @brief Adds two s21_long_decimal values with a carry.
 *
 * @param value_1 The first s21_long_decimal.
 * @param value_2 The second s21_long_decimal.
 * @param result Pointer to the result.
 * @param sign1 Sign of the first value.
 * @return The carry bit.
 */
int s21_add_with_carry(s21_long_decimal value_1, s21_long_decimal value_2,
                       s21_long_decimal *result, int sign1);
