#ifndef ISIN_H
#define ISIN_H

#include "vec3.h"

/* yon birim uzunlukta tutulur: böylece t doğrudan mesafedir ve ileride
 * "en yakın çarpma" ile epsilon karşılaştırmaları sahne ölçeğiyle aynı birimde olur. */
typedef struct {
    Vec3 kaynak;
    Vec3 yon;
} Isin;

static inline Vec3 isin_nokta(Isin isin, double t)
{
    return vec3_topla(isin.kaynak, vec3_olcekle(isin.yon, t));
}

#endif
