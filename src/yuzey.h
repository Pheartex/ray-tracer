#ifndef YUZEY_H
#define YUZEY_H

#include "ucgen.h"
#include "vec3.h"

#include <stdbool.h>
#include <stddef.h>

/* Formülle tanımlanan yüzeyleri üçgenlere böler. */

/* {0} ile başlatılır, ucgen_dizisi_birak ile bırakılır. Bellek yetmezse bellek_yok true
 * olur ve sonraki eklemeler bir şey yapmaz: binlerce eklemenin her birini değil, işin
 * sonunda bir kez denetlemek yeter. */
typedef struct {
    Ucgen *ucgenler;
    size_t sayi;
    size_t kapasite;
    bool bellek_yok;
} UcgenDizisi;

void ucgen_dizisi_birak(UcgenDizisi *dizi);

/* u ve v 0-1 aralığında. Aynı u, v hep aynı noktayı vermeli. */
typedef Vec3 (*YuzeyIslevi)(const void *sekil, double u, double v);

/* Yüzey nu x nv kareye bölünür ve u yönünde [u_ilk, u_son), v yönünde [v_ilk, v_son)
 * arasındaki kareler eklenir. Sınırlar kesir değil tamsayı: komşu iki parça ortak kenarı
 * bit bit aynı köşelerle kurar, arada ışık sızacak aralık kalmaz. */
typedef struct {
    int nu, nv;
    int u_ilk, u_son;
    int v_ilk, v_son;
} YuzeyBolgesi;

/* Normaller, u'nun arttığı yönle v'nin arttığı yönün vektörel çarpımına bakar. Yüzeyin
 * bir noktada toplandığı yerde alansız kalan üçgenler atılır. */
void yuzey_ekle(UcgenDizisi *dizi, YuzeyIslevi nokta, const void *sekil, YuzeyBolgesi bolge);

/* x, y, z kutunun merkezinden yüzlerine giden, birbirine dik üç vektör; sağ el sırasında
 * verilirse normaller dışarı bakar. */
void egik_kutu_ekle(UcgenDizisi *dizi, Vec3 merkez, Vec3 x, Vec3 y, Vec3 z);

/* Kenarları eksenlere paralel kutu. */
void kutu_ekle(UcgenDizisi *dizi, Vec3 merkez, Vec3 yari_boy);

/* a'dan b'ye kare kesitli ince çubuk; uçları açık. a ile b farklı olmalı. */
void cubuk_ekle(UcgenDizisi *dizi, Vec3 a, Vec3 b, double yari_kalinlik);

#endif
