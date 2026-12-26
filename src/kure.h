#ifndef KURE_H
#define KURE_H

#include "isin.h"
#include "vec3.h"

#include <stdbool.h>

typedef struct {
    Vec3 merkez;
    double yaricap;
} Kure;

/* t_min < t < t_max aralığındaki en yakın kesişimi bulur; yoksa false döner ve
 * *t değişmez. Işın kürenin içinden başlıyorsa bulunan nokta çıkış noktasıdır.
 *
 * Aralık çağırandan gelir: t_max'a o ana kadarki en yakın çarpma verilirse uzak
 * küreler kendiliğinden elenir; t_min ise ışının çıktığı yüzeyi atlamaya yarar.
 * Uçlar dahil değildir. */
bool kure_kesis(const Kure *kure, Isin isin, double t_min, double t_max, double *t);

/* Yüzeydeki noktada dışa bakan birim normal. */
Vec3 kure_normali(const Kure *kure, Vec3 yuzey_noktasi);

#endif
