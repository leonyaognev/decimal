#pragma once

#include <stdio.h>

#include "../../s21_decimal.h"
#include "s21_decimal_long.h"

#ifdef DEBUG
/**
 * @brief Prints the bits of an s21_decimal for debugging purposes.
 *
 * @param d The s21_decimal to print.
 */
void s21_print_decimal(s21_decimal d);
#else
#define s21_print_decimal(...)
#endif

#ifdef DEBUG
/**
 * @brief Prints the bits of an s21_long_decimal for debugging purposes.
 *
 * @param d The s21_decimal to print.
 */
void s21_print_long_decimal(s21_long_decimal d);
#else
#define s21_print_long_decimal(...)
#endif

#ifdef DEBUG
/**
 * @brief Prints the bits of an s21_long_decimal for debugging purposes.
 *
 * @param d The s21_long_decimal to print.
 */
void s21_print_long_decimal(s21_long_decimal d);
#else
#define s21_print_float_bits(...)
#endif

#ifdef DEBUG
void s21_print_float_bits(float a);
#else
#define s21_print_float_bits(...)
#endif

#ifdef DEBUG
#define s21_printf(...) printf(__VA_ARGS__);

#else
#define s21_printf(...)
#endif
