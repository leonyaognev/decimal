#include "../include/s21_decimal_long.h"

#include <string.h>

#include "../../s21_decimal.h"
#include "../include/s21_decimal_comparison_helpers.h"
#include "../include/s21_decimal_debug.h"
#include "../include/s21_decimal_support.h"

int s21_multiply_long_by_10(s21_long_decimal *d) {
  char carry = 0;
  long long part = 0;
  for (int i = 0; i < 8; ++i) {
    unsigned long long bit = (unsigned int)d->bits[i];
    part = bit * 10 + carry;
    d->bits[i] = (int)(part & 0xFFFFFFFF);
    carry = part >> 32;
  }
  return carry;
}

int s21_multiply_long_by_10_x_times(int scale, s21_long_decimal *val) {
  int carry = 0;
  for (int i = 0; i < scale; ++i) {
    carry |= s21_multiply_long_by_10(val);
  }
  return carry;
}

int s21_process_scale(s21_long_decimal *value_1, s21_long_decimal *value_2,
                      s21_long_decimal *result) {
  int scale_1 = s21_get_scale(value_1->bits[8]);
  int scale_2 = s21_get_scale(value_2->bits[8]);

  if (scale_1 > scale_2) {
    if (s21_multiply_long_by_10_x_times(scale_1 - scale_2, value_2)) {
      return 1;  // Overflow
    }
    s21_set_scale(&(result->bits[8]), scale_1);
  } else if (scale_2 > scale_1) {
    if (s21_multiply_long_by_10_x_times(scale_2 - scale_1, value_1)) {
      return 1;  // Overflow
    }
    s21_set_scale(&(result->bits[8]), scale_2);
  } else {
    s21_set_scale(&(result->bits[8]), scale_1);
  }
  return 0;
}

int s21_shift_left_with_carry(int *arr, int len_dec) {
  unsigned int carry = 0;
  for (int i = 0; i < len_dec; i++) {
    unsigned int next_carry = (arr[i] & 0x80000000) ? 1 : 0;
    arr[i] = (arr[i] << 1) | carry;
    carry = next_carry;
  }
  return carry;
}

int s21_get_bit_from_long_decimal(s21_long_decimal *dec, int bit) {
  int index = bit / 32;
  int pos = bit % 32;
  if (index >= 0 && index < 8) {
    return (dec->bits[index] >> pos) & 1;
  }
  return 0;
}

void s21_set_bit_to_long_decimal(s21_long_decimal *dec, int bit) {
  int index = bit / 32;
  int pos = bit % 32;
  if (index >= 0 && index < 8) {
    dec->bits[index] |= (1u << pos);
  }
}

void s21_create_long_from_decimal(s21_decimal dec, s21_long_decimal *long_dec) {
  memset(long_dec->bits, 0, sizeof(long_dec->bits));
  memcpy(long_dec->bits, dec.bits, 3 * sizeof(int));
  long_dec->bits[8] = dec.bits[3];
}

void s21_additional_code_long(s21_long_decimal *d) {
  s21_long_decimal one = {0};
  one.bits[0] = 1;
  s21_set_scale(&one.bits[3], s21_get_scale(d->bits[3]));
  for (int i = 0; i < 8; i++) {
    d->bits[i] = ~d->bits[i];
  }
  s21_add_with_carry(*d, one, d, 0);
}

int s21_signed_subtract_abs(s21_long_decimal value_1, s21_long_decimal value_2,
                            s21_long_decimal *result, int sign1, int sign2) {
  s21_long_decimal abs1 = value_1;
  s21_long_decimal abs2 = value_2;

  if (s21_is_greater_or_equal_mantissa(abs1.bits, abs2.bits, 7)) {
    s21_additional_code_long(&abs2);
    return s21_add_with_carry(abs1, abs2, result, sign1);
  } else {
    s21_additional_code_long(&abs1);
    return s21_add_with_carry(abs1, abs2, result, sign2);
  }
}

int s21_add_with_carry(s21_long_decimal value_1, s21_long_decimal value_2,
                       s21_long_decimal *result, int sign1) {
  unsigned long long sum = 0;
  int carry = 0;

  for (int i = 0; i < 8; i++) {
    unsigned long long bit1 = (unsigned int)value_1.bits[i];
    unsigned long long bit2 = (unsigned int)value_2.bits[i];
    sum = bit1 + bit2 + carry;
    result->bits[i] = (int)(sum & 0xFFFFFFFF);
    carry = sum >> 32;
  }

  if (sign1) {
    result->bits[8] |= (1u << 31);
  }

  return carry;
}

/**
 * @brief Performs banker's rounding on an s21_long_decimal.
 *
 * @param scale Pointer to the scale.
 * @param tmp Pointer to the s21_long_decimal.
 */
static void s21_bank_round(int *scale, s21_long_decimal *tmp) {
  unsigned long long rem = 0;
  unsigned long long rem_sum = 0;
  while (*scale > 28 ||
         (*scale > 0 && (tmp->bits[3] || tmp->bits[4] || tmp->bits[5] ||
                         tmp->bits[6] || tmp->bits[7]))) {
    rem = 0;
    for (int i = 7; i >= 0; --i) {
      unsigned long long part =
          ((unsigned long long)rem << 32) | (unsigned int)tmp->bits[i];
      tmp->bits[i] = part / 10;
      rem = part % 10;
    }
    rem_sum += rem % 10;
    (*scale)--;
  }

  // Check for rounding
  if ((rem >= 5 && rem_sum > 5) || ((rem == 5 && (tmp->bits[0] & 1)))) {
    s21_long_decimal one = {0};
    one.bits[0] = 1;
    s21_add_with_carry(*tmp, one, tmp, 0);
  }
}

/**
 * @brief Checks for overflow in an s21_long_decimal.
 *
 * @param ov Pointer to the overflow flag.
 * @param tmp Pointer to the s21_long_decimal.
 */
static void s21_check_long_overflow(int *ov, s21_long_decimal *tmp) {
  for (int i = 7; i >= 3; --i) {
    if (tmp->bits[i]) {
      *ov = 1;
      break;
    }
  }
}

int s21_long_decimal_to_decimal_with_bankround(const s21_long_decimal *src,
                                               s21_decimal *dst, int scale,
                                               int sign) {
  s21_long_decimal tmp = *src;

  int is_overflow = 0;
  if (scale > 28) {
    is_overflow = 1;
  }
  s21_check_long_overflow(&is_overflow, &tmp);

  if (is_overflow) {
    s21_bank_round(&scale, &tmp);
  }

  is_overflow = 0;
  s21_check_long_overflow(&is_overflow, &tmp);

  if (is_overflow) {
    if (sign) {
      return 2;
    } else {
      return 1;
    }
  }

  for (int i = 0; i < 3; ++i) {
    dst->bits[i] = tmp.bits[i];
  }
  dst->bits[3] = 0;
  s21_set_scale(&dst->bits[3], scale);
  if (sign) {
    dst->bits[3] |= (1u << 31);
  }

  return 0;
}
