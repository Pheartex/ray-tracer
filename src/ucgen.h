#ifndef UCGEN_H
#define UCGEN_H

#include "isin.h"
#include "vec3.h"

#include <stdbool.h>

/* Köşelere dışarıdan bakınca a, b, c saat yönünün tersine sıralanır; normal o tarafa
 * bakar. Doğrudan doldurulmaz, ucgen_kur ile kurulur: böylece elde bir Ucgen varsa
 * normali kesinlikle geçerlidir ve çarpma anında bunu denetlemek gerekmez. */
typedef struct {
    Vec3 a, b, c;
    Vec3 normal;
} Ucgen;

/* Üçgenin alanı yoksa (çakışan ya da aynı doğru üzerindeki köşeler) normali de yoktur:
 * false döner ve *ucgen değişmez. */
bool ucgen_kur(Ucgen *ucgen, Vec3 a, Vec3 b, Vec3 c);

/* Sözleşme kure_kesis ile aynı: uçlar hariç t_min < t < t_max, bulunamazsa false
 * döner ve *t değişmez. İki yüz de görünür, kenarlar üçgene dahildir. */
bool ucgen_kesis(const Ucgen *ucgen, Isin isin, double t_min, double t_max, double *t);

#endif
