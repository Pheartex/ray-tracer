#ifndef RENK_H
#define RENK_H

#include <stdint.h>

/* Tüm ışık hesabı doğrusal değerlerle yapılır: iki kat ışık, iki kat sayı. Ekran
 * ise sRGB bekler. Dönüşüm yalnızca burada ve en sonda yapılır; aradaki
 * toplama ve ortalamalar kodlanmış değerlerle yapılsaydı yanlış çıkardı. */

/* Doğrusal ışığı sRGB'ye kodlar; sonuç 0-1 aralığına kırpılır, NaN 0 olur. */
double srgb_kodla(double dogrusal);

/* Aynı dönüşümün 8 bitlik hali. */
uint8_t renk_bayta(double dogrusal);

#endif
