#ifndef DUZLEM_H
#define DUZLEM_H

#include "isin.h"
#include "vec3.h"

#include <stdbool.h>

/* Sonsuz düzlem: üzerindeki herhangi bir nokta ve birim normal. */
typedef struct {
    Vec3 nokta;
    Vec3 normal;
} Duzlem;

/* Sözleşme kure_kesis ile aynı: uçlar hariç t_min < t < t_max, bulunamazsa false
 * döner ve *t değişmez. Düzlemin iki yüzü de görünür. */
bool duzlem_kesis(const Duzlem *duzlem, Isin isin, double t_min, double t_max, double *t);

#endif
