#ifndef YONCA_H
#define YONCA_H

/* Ölçüm programlarının ortak modeli. */

#include "ucgen.h"
#include "vec3.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>

static inline Vec3 yonca_egrisi(double aci)
{
    const double r = 2.0 + cos(3.0 * aci);
    return vec3(r * cos(2.0 * aci), r * sin(2.0 * aci), sin(3.0 * aci));
}

/* Yonca düğümü biçiminde kıvrılan boru. Kendi üstüne gölge düşürüp kendini kapattığı
 * için bir küreden daha zorlu; biçimi bilinen, dosya gerektirmeyen bir model.
 * Dizi free ile bırakılır. */
static inline Ucgen *yonca_kur(int halka, int kenar, size_t *sayi)
{
    const double boru = 0.52;
    const double olcek = 0.45;
    const Vec3 konum = vec3(0.0, 0.6, -5.5);
    Vec3 *koseler = malloc((size_t)halka * (size_t)kenar * sizeof *koseler);
    Ucgen *ucgenler = malloc((size_t)halka * (size_t)kenar * 2 * sizeof *ucgenler);
    if (koseler == NULL || ucgenler == NULL) {
        free(koseler);
        free(ucgenler);
        return NULL;
    }

    for (int i = 0; i < halka; ++i) {
        const Vec3 p = yonca_egrisi(2.0 * PI * i / halka);
        const Vec3 q = yonca_egrisi(2.0 * PI * i / halka + 1e-3);
        /* Borunun kesiti eğriye dik olmalı: ileri, yan ve dik birbirine dik üç yön. */
        const Vec3 ileri = vec3_cikar(q, p);
        const Vec3 yan = vec3_normalize(vec3_capraz(ileri, vec3_topla(p, q)));
        const Vec3 dik = vec3_normalize(vec3_capraz(yan, ileri));
        for (int j = 0; j < kenar; ++j) {
            const double aci = 2.0 * PI * j / kenar;
            const Vec3 sapma = vec3_topla(vec3_olcekle(dik, boru * cos(aci)),
                                          vec3_olcekle(yan, boru * sin(aci)));
            koseler[i * kenar + j] =
                vec3_topla(vec3_olcekle(vec3_topla(p, sapma), olcek), konum);
        }
    }

    size_t n = 0;
    for (int i = 0; i < halka; ++i) {
        for (int j = 0; j < kenar; ++j) {
            const int sonraki_i = (i + 1) % halka;
            const int sonraki_j = (j + 1) % kenar;
            const Vec3 a = koseler[i * kenar + j];
            const Vec3 b = koseler[sonraki_i * kenar + j];
            const Vec3 c = koseler[sonraki_i * kenar + sonraki_j];
            const Vec3 d = koseler[i * kenar + sonraki_j];
            n += ucgen_kur(&ucgenler[n], a, b, c);
            n += ucgen_kur(&ucgenler[n], a, c, d);
        }
    }
    free(koseler);
    *sayi = n;
    return ucgenler;
}

#endif
