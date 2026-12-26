#ifndef BVH_H
#define BVH_H

#include "isin.h"
#include "ucgen.h"
#include "vec3.h"

#include <stdbool.h>
#include <stddef.h>

/* Kutu ağacı (bounding volume hierarchy). Işın bir kutuyu ıskalıyorsa içindeki
 * üçgenlerin hiçbirine çarpamaz; hepsi tek bir testle elenir. */

/* Ağacın en çok inebileceği derinlik. Dolaşırken kullanılan yığının boyu da budur:
 * sınır kurulurken konduğu için yığın hiçbir modelde taşmaz. */
enum { BVH_EN_DERIN = 64 };

/* Kenarları eksenlere paralel kutu. */
typedef struct {
    Vec3 en_az, en_cok;
} Kutu;

typedef struct {
    Kutu kutu;
    /* Yaprakta ilk üçgenin sırası. Ara düğümde sol çocuğun sırası; sağ çocuk hep onun
     * hemen arkasındadır, ayrıca saklanmaz. */
    size_t ilk;
    /* Yapraktaki üçgen sayısı; ara düğümde 0. */
    size_t sayi;
} BvhDugum;

/* Düğümlerin sahibi ağaçtır, üçgenlerin sahibi çağıran. İlk düğüm köktür. */
typedef struct {
    BvhDugum *dugumler;
    size_t dugum_sayisi;
    const Ucgen *ucgenler;
} Bvh;

/* Üçgenlerin dizideki yerini değiştirir: aynı yapraktakiler yan yana gelir ve ayrı bir
 * sıra dizisi gerekmez. Ağaç yaşadıkça dizi yerinde kalmalı ve üçgenler taşınmamalı.
 * sayi > 0 olmalı. Bellek yetmezse false döner, *bvh boş kalır. */
bool bvh_kur(Bvh *bvh, Ucgen *ucgenler, size_t sayi);

/* Boş ya da zaten bırakılmış ağaçta da güvenlidir. */
void bvh_birak(Bvh *bvh);

/* Bütün üçgenleri tek tek denemekle aynı sonucu verir: t_min < t < t_max aralığındaki
 * en yakın üçgen; yoksa NULL döner ve *t değişmez. */
const Ucgen *bvh_kesis(const Bvh *bvh, Isin isin, double t_min, double t_max, double *t);

/* Aralıkta herhangi bir üçgen var mı? İlk bulduğunda durur. */
bool bvh_engel_var(const Bvh *bvh, Isin isin, double t_min, double t_max);

#endif
