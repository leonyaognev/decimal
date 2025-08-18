#include <stdio.h>

#include "../../s21_decimal.h"
#include "../include/s21_decimal_long.h"
#include "../include/s21_decimal_support.h"

void s21_print_decimal(s21_decimal d) {
  printf("Decimal bits:\n");
  for (int i = 0; i < 4; i++) {
    printf("bits[%d] = %u (0x%08X)\n", i, d.bits[i], d.bits[i]);
  }
  for (int i = 2; i >= 0; i--) {
    printf("%08x", d.bits[i]);
  }
  printf("\n");
}

void s21_print_long_decimal(s21_long_decimal d) {
  printf("Long Decimal bits:\n");
  for (int i = 0; i < 9; i++) {
    printf("bits[%d] = %u (0x%08X)\n", i, d.bits[i], d.bits[i]);
  }
  for (int i = 7; i >= 0; i--) {
    printf("%08x", d.bits[i]);
  }
  printf("\n");
}

void s21_print_float_bits(float a) {
  int bit = 0;
  float_int_conv value = {.val_f = a};

  for (int i = 31; i > 0; i--) {
    bit = (value.val_uint >> i) & 1;
    if (i == 31 || i == 23) {
      printf("%d ", bit);
    } else {
      printf("%d", bit);
    }
  }
  printf("\n");
}
