#include "sarnic.h"

#include <math.h>
#include <stddef.h>

enum { SIRA = 4, DERINLIK = 14 };

/* Sütunların yan yana ve arkaya doğru aralığı. */
static const double YAN_ARA = 3.2;
static const double ARKA_ARA = 3.0;

/* Kemerlerin başladığı yükseklik, başlıkların üstü. */
static const double KEMER_TABANI = 4.2;

static Vec3 sutun_yeri(int i, int j)
{
    return vec3(YAN_ARA * (i - (SIRA - 1) / 2.0), 0.0, -3.0 - ARKA_ARA * j);
}

/* --- Sütun --- */

/* Döndürülerek cisme çevrilen kesitin bir noktası. */
typedef struct {
    double yaricap, y;
} Kesit;

typedef struct {
    Vec3 yer;
    const Kesit *kesit;
    int parca;
    /* 0 ise düz; değilse yivlerin yarıçapa oranla derinliği. */
    double yiv;
} Torna;

/* Sütunun gövdesi ortada hafifçe şişkin (entasis): düz çizilen sütun göze ortası
 * çökükmüş gibi görünür, antik ustalar da böyle düzeltirdi. */
static const Kesit GOVDE[] = {
    {0.300, 0.55}, {0.312, 0.95}, {0.318, 1.45}, {0.316, 1.95},
    {0.308, 2.45}, {0.296, 2.95}, {0.280, 3.45},
};

static const Kesit KAIDE[] = {
    {0.560, -0.60}, {0.560, 0.10}, {0.545, 0.12}, {0.470, 0.12}, {0.500, 0.14}, {0.518, 0.17},
    {0.522, 0.20},  {0.515, 0.23}, {0.495, 0.26}, {0.460, 0.28}, {0.415, 0.30}, {0.395, 0.33},
    {0.395, 0.36},  {0.410, 0.39}, {0.425, 0.41}, {0.428, 0.44}, {0.418, 0.47}, {0.395, 0.49},
    {0.340, 0.50},  {0.330, 0.53}, {0.320, 0.57}, {0.250, 0.57},
};

static const Kesit BASLIK[] = {
    {0.240, 3.43}, {0.300, 3.43}, {0.322, 3.45}, {0.328, 3.48}, {0.322, 3.51}, {0.300, 3.53},
    {0.288, 3.56}, {0.290, 3.62}, {0.305, 3.70}, {0.332, 3.78}, {0.372, 3.86}, {0.425, 3.93},
    {0.480, 3.99}, {0.500, 4.02}, {0.500, 4.05}, {0.530, 4.05}, {0.530, 4.20}, {0.000, 4.20},
};

static Vec3 torna_noktasi(const void *sekil, double u, double v)
{
    enum { YIV_SAYISI = 20 };
    const Torna *t = sekil;
    /* Kesit tam noktalarında okunuyor: kare sayısı parça sayısına eşit veriliyor. */
    const Kesit k = t->kesit[(int)(u * t->parca + 0.5)];
    /* v = 1, v = 0 ile aynı köşe olmalı; sin(2 pi) tam sıfır değil. */
    const double aci = v >= 1.0 ? 0.0 : 2.0 * PI * v;
    double r = k.yaricap;
    if (t->yiv > 0.0) {
        r *= 1.0 - t->yiv * sin(PI * fmod(v * YIV_SAYISI, 1.0));
    }
    return vec3_topla(t->yer, vec3(r * cos(aci), k.y, r * sin(aci)));
}

static void torna_ekle(UcgenDizisi *dizi, Vec3 yer, const Kesit *kesit, size_t nokta, double yiv,
                       int cevre)
{
    const int parca = (int)nokta - 1;
    const Torna torna = {yer, kesit, parca, yiv};
    /* u aşağıdan yukarı, v çevrede arttığı için normaller dışarı bakar. */
    yuzey_ekle(dizi, torna_noktasi, &torna,
               (YuzeyBolgesi){.nu = parca, .nv = cevre, .u_son = parca, .v_son = cevre});
}

/* --- Kemer --- */

enum { KEMER_TASI = 17, TAS_KARESI = 3, KEMER_KARESI = KEMER_TASI * TAS_KARESI };

typedef struct {
    Vec3 bas;
    /* Bir ayaktan ötekine doğru birim yön ve ona dik yatay yön. */
    Vec3 boyuna, enine;
    double aciklik;
    double yaricap;
    /* Taş halkanın dış yarıçapı ya da üstteki duvarın kemer tabanından yüksekliği. */
    double dis;
    double yari_en;
} Kemer;

static Vec3 kemer_yerlestir(const Kemer *k, double boy, double yukari, double en)
{
    return vec3_topla(vec3_topla(k->bas, vec3(0.0, yukari, 0.0)),
                      vec3_topla(vec3_olcekle(k->boyuna, boy), vec3_olcekle(k->enine, en)));
}

/* Kesitin dört köşesi v ile sırayla dolaşılıyor: alt arka, alt ön, üst ön, üst arka. */
static bool kesitte_ustte(double v)
{
    return v > 0.4 && v < 0.9;
}

static double kesit_yani(double v)
{
    return v > 0.1 && v < 0.6 ? 1.0 : -1.0;
}

/* İki renkli taş halka. */
static Vec3 halka_noktasi(const void *sekil, double u, double v)
{
    const Kemer *k = sekil;
    const double aci = PI * u;
    const double r = kesitte_ustte(v) ? k->dis : k->yaricap;
    return kemer_yerlestir(k, k->aciklik / 2.0 - r * cos(aci), r * sin(aci),
                           kesit_yani(v) * k->yari_en);
}

/* Halkanın üstünü düz bir sıraya tamamlayan duvar. İlk ve son kare, kemerin ayağı ile
 * sütunun ekseni arasındaki düz parça; onlar olmasa başlığın üstünde boşluk kalırdı. */
static Vec3 duvar_noktasi(const void *sekil, double u, double v)
{
    const Kemer *k = sekil;
    const int i = (int)(u * (KEMER_KARESI + 2) + 0.5);
    double boy = i == 0 ? 0.0 : k->aciklik;
    double alt = 0.0;
    if (i > 0 && i < KEMER_KARESI + 2) {
        const double aci = PI * (i - 1) / KEMER_KARESI;
        boy = k->aciklik / 2.0 - k->yaricap * cos(aci);
        alt = k->yaricap * sin(aci);
    }
    return kemer_yerlestir(k, boy, kesitte_ustte(v) ? k->dis : alt, kesit_yani(v) * k->yari_en);
}

static void kemer_ekle(Dekor *dekor, Vec3 bas, Vec3 son)
{
    const Vec3 fark = vec3_cikar(son, bas);
    const Vec3 boyuna = vec3_normalize(fark);
    Kemer k = {.bas = vec3_topla(bas, vec3(0.0, KEMER_TABANI, 0.0)),
               .boyuna = boyuna,
               .enine = vec3(-boyuna.z, 0.0, boyuna.x),
               .aciklik = vec3_uzunluk(fark),
               .yari_en = 0.22};
    k.yaricap = k.aciklik / 2.0 - 0.30;
    k.dis = k.yaricap + 0.42;
    yuzey_ekle(&dekor->parcalar[SARNIC_TAS], duvar_noktasi, &k,
               (YuzeyBolgesi){.nu = KEMER_KARESI + 2, .nv = 4, .u_son = KEMER_KARESI + 2,
                              .v_son = 4});

    /* Halka duvardan biraz geniş ve biraz aşağıda: yüzeyleri çakışsaydı ışın hangisine
     * çarpacağını yuvarlama hatasına göre seçer, taşlar benek benek görünürdü. */
    k.yaricap -= 0.02;
    k.dis = k.yaricap + 0.27;
    k.yari_en = 0.255;
    for (int tas = 0; tas < KEMER_TASI; ++tas) {
        yuzey_ekle(&dekor->parcalar[tas % 2 == 0 ? SARNIC_KOYU_KEMER : SARNIC_ACIK_KEMER],
                   halka_noktasi, &k,
                   (YuzeyBolgesi){.nu = KEMER_KARESI,
                                  .nv = 4,
                                  .u_ilk = tas * TAS_KARESI,
                                  .u_son = (tas + 1) * TAS_KARESI,
                                  .v_son = 4});
    }
}

/* --- Sahne --- */

#define ELEMAN(dizi) (sizeof(dizi) / sizeof(dizi)[0])

bool sarnic_kur(Dekor *dekor)
{
    *dekor = (Dekor){0};
    for (int j = 0; j < DERINLIK; ++j) {
        /* Uzaktaki sütun birkaç piksel; öndekinin üçgen sayısı orada boşa giderdi. */
        const int cevre = j < 4 ? 160 : 80;
        for (int i = 0; i < SIRA; ++i) {
            const Vec3 yer = sutun_yeri(i, j);
            torna_ekle(&dekor->parcalar[SARNIC_TAS], yer, GOVDE, ELEMAN(GOVDE), 0.07, cevre);
            torna_ekle(&dekor->parcalar[SARNIC_OYMA], yer, KAIDE, ELEMAN(KAIDE), 0.0, cevre);
            torna_ekle(&dekor->parcalar[SARNIC_OYMA], yer, BASLIK, ELEMAN(BASLIK), 0.0, cevre);
            if (j + 1 < DERINLIK) {
                kemer_ekle(dekor, yer, sutun_yeri(i, j + 1));
            }
            if (i + 1 < SIRA) {
                kemer_ekle(dekor, yer, sutun_yeri(i + 1, j));
            }
        }
    }
    dekor->malzemeler[SARNIC_TAS] = malzeme_mat(vec3(0.66, 0.52, 0.38));
    dekor->malzemeler[SARNIC_OYMA] = malzeme_mat(vec3(0.74, 0.64, 0.50));
    dekor->malzemeler[SARNIC_ACIK_KEMER] = malzeme_mat(vec3(0.78, 0.68, 0.53));
    dekor->malzemeler[SARNIC_KOYU_KEMER] = malzeme_mat(vec3(0.50, 0.17, 0.10));
    dekor->parca_sayisi = SARNIC_PARCA;

    dekor->kure = (SahneKuresi){{vec3(0.0, 1.50, -4.5), 0.95}, malzeme_cam(1.5)};
    dekor->kure_var = true;
    const Malzeme su = malzeme_parlak(vec3(0.02, 0.07, 0.07), 0.60);
    dekor->zemin = (SahneDuzlemi){.duzlem = {vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)},
                                  .malzeme_a = su,
                                  .malzeme_b = su,
                                  .kare_boyu = 1.0,
                                  .dalga = 0.012};
    dekor->hava = (Hava){.ufuk = vec3(1.20, 0.78, 0.48),
                         .tepe = vec3(0.12, 0.30, 0.68),
                         .gunes = vec3(1.0, 0.78, 0.52)};
    dekor->gunes_yonu = vec3(0.80, 0.55, 0.28);
    dekor->gunes_gucu = 2.2;
    dekor->ortam = 0.35;
    dekor->kamera_konumu = vec3(0.0, 1.55, 3.4);
    dekor->kamera_hedefi = vec3(0.0, 2.75, -10.0);
    dekor->kamera_fov = 48.0;
    dekor->poz = -0.75;
    return dekor_tamamla(dekor);
}
