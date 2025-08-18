#include "../include/s21_decimal_support.h"

#include <string.h>

#include "../../s21_decimal.h"
#include "../include/s21_decimal_debug.h"

int s21_get_scale(int bits) { return (bits >> 16) & 0xFF; }

void s21_set_scale(int *bits, int scale) {
  *bits = (*bits & ~(0xFF << 16)) | ((scale & 0xFF) << 16);
}

int s21_get_sign(int bits) { return (bits >> 31) & 1; }

void s21_set_sign(int *bits, int sign) {
  if (sign) {
    *bits |= (1u << 31);
  } else {
    *bits &= ~(1u << 31);
  }
}

int s21_multiply_by_10(s21_decimal *d) {
  unsigned int carry = 0;
  unsigned long long part = 0;
  for (int i = 0; i < 3; ++i) {
    unsigned long long bit = (unsigned int)d->bits[i];
    part = bit * 10 + carry;
    d->bits[i] = (int)(part & 0xFFFFFFFF);
    carry = part >> 32;
  }
  return carry;
}

int s21_multiply_by_10_x_times(int scale, s21_decimal *val) {
  int carry = 0;
  for (int i = 0; i < scale; ++i) {
    carry |= s21_multiply_by_10(val);
  }
  return carry;
}

int s21_divide_by_10(s21_decimal *d) {
  unsigned long long remainder = 0;
  for (int i = 2; i >= 0; --i) {
    unsigned long long value = (remainder << 32) | (unsigned int)d->bits[i];
    d->bits[i] = (unsigned int)(value / 10);
    remainder = value % 10;
  }
  return (int)remainder;
}

void s21_normalize_scale(s21_decimal *dec) {
  int scale = s21_get_scale(dec->bits[3]);

  while (scale > 0) {
    s21_decimal temp = *dec;
    int rem = s21_divide_by_10(dec);
    if (rem != 0) {
      *dec = temp;  // Restore original value if division results in a remainder
      break;
    }
    scale--;
  }

  s21_set_scale(&dec->bits[3], scale);
}

void s21_clear_decimal(s21_decimal *result) {
  memset(result->bits, 0, sizeof(result->bits));
}

unsigned char s21_get_scale_from_float(float a) {
  unsigned char scale = 0;
  float_int_conv value = {.val_f = a};
  scale = (value.val_uint >> 23) & 0xFF;
  return scale;
}

unsigned int s21_get_fraction_from_float(float a) {
  unsigned int fract = 0;
  float_int_conv value = {.val_f = a};
  fract = value.val_uint & 0x7FFFFF;
  return fract;
}

int s21_is_inf(float a) {
  int flag = 0;
  unsigned char scale = s21_get_scale_from_float(a);
  unsigned int fract = s21_get_fraction_from_float(a);

  if (scale == 255 && fract == 0) {
    flag = 1;
  } else {
    flag = 0;
  }
  return flag;
}

int s21_is_nan(float a) {
  int flag = 0;
  unsigned char scale = s21_get_scale_from_float(a);
  unsigned int fract = s21_get_fraction_from_float(a);

  if (scale == 255 && fract != 0) {
    flag = 1;
  } else {
    flag = 0;
  }
  return flag;
}

int s21_remove_char(char *str, char ch) {
  if (!str) {
    return -1;
  }

  char *src = str;
  char *dst = str;

  int scale = 0;

  while (*src) {
    if (*src == ch) {
      src++;
      scale = 0;
      continue;
    }
    *dst++ = *src;
    src++;
    scale++;
  }
  scale--;
  *dst = '\0';
  return scale;
}
