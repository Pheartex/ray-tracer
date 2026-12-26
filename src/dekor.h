#ifndef DEKOR_H
#define DEKOR_H

#include "bvh.h"
#include "kamera.h"
#include "sahne.h"
#include "yuzey.h"

#include <stdbool.h>

/* Geometrisi formülle üretilen sahnelerin ortak iskeleti. Her sahne kendi parçalarını,
 * ışığını ve kamerasını doldurur; ağaçları kurmak, birbirine bağlamak ve bırakmak burada. */

enum { DEKOR_EN_COK_PARCA = 40 };

/* sahne aynı yapının öteki alanlarını gösterir: tamamlandıktan sonra yapı taşınmamalı ve
 * kopyalanmamalı. */
typedef struct {
    /* Malzeme model başına olduğu için her renk ayrı bir parça. */
    UcgenDizisi parcalar[DEKOR_EN_COK_PARCA];
    Malzeme malzemeler[DEKOR_EN_COK_PARCA];
    int parca_sayisi;

    SahneDuzlemi zemin;
    SahneKuresi kure;
    bool kure_var;
    Hava hava;
    Vec3 gunes_yonu;
    double gunes_gucu;
    double ortam;

    Vec3 kamera_konumu;
    Vec3 kamera_hedefi;
    double kamera_fov;
    /* Durak cinsinden. */
    double poz;

    /* Buradan sonrasını dekor_tamamla doldurur. */
    Bvh agaclar[DEKOR_EN_COK_PARCA];
    SahneModeli modeller[DEKOR_EN_COK_PARCA];
    Sahne sahne;
} Dekor;

/* Bir sahnenin kurucusu: boş dekoru doldurur ve tamamlar. Bellek yetmezse false döner ve
 * ayrılan her şey bırakılmış olur. */
typedef bool (*DekorKurucu)(Dekor *dekor);

/* Üçgenler eklendikten sonra çağrılır; kurucuların son işi. gunes_yonu birim uzunlukta
 * olmak zorunda değil. */
bool dekor_tamamla(Dekor *dekor);

/* Boş ya da zaten bırakılmış dekorda da güvenlidir. */
void dekor_birak(Dekor *dekor);

bool dekor_kamerasi(const Dekor *dekor, Kamera *kamera, double en_boy);

#endif
