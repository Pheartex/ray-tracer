#ifndef DIZI_H
#define DIZI_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

/* Kapasiteyi ikiye katlar: teker teker büyütmek n eleman için n² kopya demekti.
 * Bellek yetmezse NULL döner; eski dizi olduğu gibi kalır ve bırakmak çağırana düşer. */
static inline void *dizi_buyut(void *dizi, size_t *kapasite, size_t eleman_boyu)
{
    if (*kapasite > SIZE_MAX / 2 / eleman_boyu) {
        return NULL;
    }
    const size_t yeni_kapasite = *kapasite == 0 ? 64 : *kapasite * 2;
    void *yeni = realloc(dizi, yeni_kapasite * eleman_boyu);
    if (yeni != NULL) {
        *kapasite = yeni_kapasite;
    }
    return yeni;
}

#endif
