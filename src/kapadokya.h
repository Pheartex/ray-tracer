#ifndef KAPADOKYA_H
#define KAPADOKYA_H

#include "dekor.h"

#include <stdbool.h>

/* Gün doğumunda Kapadokya. Su y = 0'da, kamera +z tarafında kıyıya bakar. */

enum { KAPADOKYA_BALON = 8 };

/* Parçaların sırası. */
enum {
    KAPADOKYA_ARAZI = 0,
    KAPADOKYA_KAYA,
    KAPADOKYA_SAPKA,
    KAPADOKYA_SEPET,
    KAPADOKYA_BEYAZ,
    KAPADOKYA_KUMAS,
    KAPADOKYA_PARCA = KAPADOKYA_KUMAS + KAPADOKYA_BALON
};

bool kapadokya_kur(Dekor *dekor);

/* Arazinin yüksekliği; eksi değer suyun altı. */
double kapadokya_arazi(double x, double z);

#endif
