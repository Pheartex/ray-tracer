#include "kontrol.h"
#include "sarnic.h"

static bool carpiyor(const Dekor *d, Isin isin, double en_cok, double *t)
{
    Carpma c;
    Sahne yalniz_modeller = d->sahne;
    yalniz_modeller.kure_sayisi = 0;
    yalniz_modeller.duzlem_sayisi = 0;
    if (!sahne_kesis(&yalniz_modeller, isin, 0.0, en_cok, &c)) {
        return false;
    }
    *t = c.t;
    return true;
}

/* İlk sıranın kemerlerine önden bakan ışınlar: duvarın her yeri dolu, kemerin içi boş
 * olmalı. Başlıkların tam üstü de sınanıyor; iki kemerin birleştiği yerde kolayca üçgen
 * bir boşluk kalır. */
static void kemerler(Kontrol *k, const Dekor *d)
{
    int delik = 0;
    int dolu_kemer = 0;
    int dolu = 0;
    int bos = 0;
    for (double x = -4.79; x < 4.79; x += 0.037) {
        /* En yakın kemerin ortasına yatay uzaklık. */
        const double orta = fabs(x) <= 1.6 ? 0.0 : 3.2;
        const double dx = fabs(x) - orta;
        for (double y = 4.215; y < 5.90; y += 0.031) {
            const double r = sqrt(dx * dx + (y - 4.2) * (y - 4.2));
            const Isin isin = {vec3(x, y, 0.0), vec3(0.0, 0.0, -1.0)};
            double t;
            /* İlk sıra z = -3 çevresinde; arkadaki sıralar sayılmıyor. */
            const bool carpti = carpiyor(d, isin, 3.3, &t);
            if (r > 1.32) {
                ++dolu;
                delik += !carpti;
            } else if (r < 1.26 && fabs(fabs(x) - 1.6) > 0.55 && fabs(fabs(x) - 4.8) > 0.55) {
                ++bos;
                dolu_kemer += carpti;
            }
        }
    }
    KONTROL(k, dolu > 1000 && bos > 1000);
    KONTROL(k, delik == 0);
    KONTROL(k, dolu_kemer == 0);
}

/* Her sütunun ekseni boyunca, her yönden: kaide ile gövde ve gövde ile başlık arasında
 * ışık geçen bir halka kalmamalı. Adım 4 mm: daha seyrek tarama ince boşluğu atlıyor. */
static void sutunlar(Kontrol *k, const Dekor *d)
{
    int delik = 0;
    int kalin = 0;
    for (int sutun = 0; sutun < 4; ++sutun) {
        const double x = 3.2 * (sutun - 1.5);
        for (double y = -0.5; y < 4.19; y += 0.0037) {
            for (int yon = 0; yon < 8; ++yon) {
                const double aci = 0.1 + yon * PI / 4.0;
                const Vec3 disari = vec3(cos(aci), 0.0, sin(aci));
                const Isin isin = {vec3_topla(vec3(x, y, -6.0), vec3_olcekle(disari, 0.9)),
                                   vec3_olcekle(disari, -1.0)};
                double t;
                const bool carpti = carpiyor(d, isin, 0.9, &t);
                delik += !carpti;
                /* Gövde 0.25'ten ince, kaide 0.57'den geniş olmamalı. */
                kalin += carpti && (0.9 - t < 0.25 || 0.9 - t > 0.57);
            }
        }
    }
    KONTROL(k, delik == 0);
    KONTROL(k, kalin == 0);
}

static void bosluklar(Kontrol *k, const Dekor *d)
{
    /* Küre suya ve taşlara, kamera hiçbir şeye değmiyor. Sütunların dibi suyun altında. */
    double kureye = 1e9;
    double kameraya = 1e9;
    double en_alcak = 1e9;
    for (int p = 0; p < d->parca_sayisi; ++p) {
        const UcgenDizisi *parca = &d->parcalar[p];
        KONTROL(k, parca->sayi > 0);
        for (size_t i = 0; i < parca->sayi; ++i) {
            const Vec3 a = parca->ucgenler[i].a;
            kureye = fmin(kureye, vec3_uzunluk(vec3_cikar(a, d->kure.kure.merkez)));
            kameraya = fmin(kameraya, vec3_uzunluk(vec3_cikar(a, d->kamera_konumu)));
            en_alcak = fmin(en_alcak, a.y);
        }
    }
    KONTROL(k, kureye > d->kure.kure.yaricap + 0.1);
    KONTROL(k, d->kure.kure.merkez.y - d->kure.kure.yaricap > 0.1);
    KONTROL(k, kameraya > 1.0);
    KONTROL(k, en_alcak < -0.3);
}

int main(void)
{
    Kontrol k = {0};
    static Dekor dekor;
    KONTROL(&k, sarnic_kur(&dekor));
    KONTROL(&k, dekor.parca_sayisi == SARNIC_PARCA);
    kemerler(&k, &dekor);
    sutunlar(&k, &dekor);
    bosluklar(&k, &dekor);
    dekor_birak(&dekor);
    return kontrol_bitir(&k, "sarnic");
}
