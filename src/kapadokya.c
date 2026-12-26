#include "kapadokya.h"

#include "gurultu.h"

#include <math.h>
#include <stddef.h>

static const Vec3 KAMERA_KONUMU = {0.0, 1.5, 3.5};

/* --- Arazi --- */

double kapadokya_arazi(double x, double z)
{
    const double kiyi = -10.6 - 1.2 * sin(0.22 * x) - 0.05 * x;
    const double icerisi = kiyi - z;
    if (icerisi < 0.0) {
        return -0.3 + 0.3 * fmax(icerisi, -1.0);
    }
    /* Kıyıda düz bir kumsal, içeride tepeler: ikisi de kıyıdan uzaklaştıkça yavaş yavaş
     * devreye giriyor ki su kenarında duvar oluşmasın. Üs, gürültünün orta değerlerini
     * bastırıp vadileri genişletiyor. */
    const double kumsal = 1.1 * (1.0 - exp(-0.7 * icerisi));
    const double tepe = 13.0 * pow(kat_gurultu(0.09 * x + 3.0, 0.09 * z), 1.6);
    /* Orta değerin mutlak farkı keskin dipli oluklar verir: yağmurun tüfte açtığı yarıklar.
     * Düz gürültü yalnızca yuvarlak kum tepesi üretiyordu. */
    const double oluk = fabs(2.0 * kat_gurultu(0.30 * x + 11.0, 0.22 * z) - 0.97);
    /* En ince katının dalga boyu 0.13: kıyıdaki üçgenlerin üç katı. Daha incesi üçgenlerin
     * arasına düşer ve tümsek yerine rastgele parlayan yüzler verirdi. */
    const double puruz = 0.6 * kat_gurultu(0.45 * x, 0.45 * z);
    return -0.3 + kumsal + (1.0 - exp(-0.10 * icerisi)) * (tepe + 3.2 * oluk + puruz);
}

/* Izgara kare değil, kameradan açılan bir yelpaze: kareler uzaklıkla orantılı büyüdüğü
 * için ekranda hep aynı boyda görünür. Eşit kareler önde köşeli durur, arkada bir
 * piksele yüzlerce üçgen harcardı. */
static Vec3 arazi_noktasi(const void *sekil, double u, double v)
{
    (void)sekil;
    const double yakin = 11.5;
    const double uzak = 73.5;
    const double yari_en = 1.05;
    const double uzaklik = yakin * pow(uzak / yakin, u);
    const double x = KAMERA_KONUMU.x + yari_en * uzaklik * (2.0 * v - 1.0);
    const double z = KAMERA_KONUMU.z - uzaklik;
    return vec3(x, kapadokya_arazi(x, z), z);
}

/* v'yi tam tura çevirir. sin(2 pi) tam sıfır çıkmadığı için v = 1, v = 0'a eşitleniyor;
 * yoksa turun kapandığı yerde saç teli kadar bir yarık kalırdı. */
static double tur_acisi(double v)
{
    return v >= 1.0 ? 0.0 : 2.0 * PI * v;
}

/* --- Peri bacaları --- */

typedef struct {
    double x, z;
    double olcek;
    /* Ölçeklenmeden önceki gövde yüksekliği. */
    double boy;
} Baca;

static const Baca BACALAR[] = {
    {-6.6, -13.0, 1.00, 3.4}, {-5.3, -13.9, 0.80, 2.6},  {-8.3, -14.6, 1.25, 3.8},
    {-4.3, -13.0, 0.50, 2.2}, {5.3, -13.2, 0.75, 2.7},   {7.0, -14.2, 1.20, 3.7},
    {8.5, -13.4, 0.75, 2.9},  {4.3, -14.6, 0.50, 2.4},   {-11.5, -16.0, 1.35, 3.1},
    {11.6, -16.5, 1.40, 3.6}, {0.9, -19.5, 0.80, 2.8},   {-1.1, -21.0, 1.00, 3.3},
    {2.3, -21.0, 0.60, 2.6},  {-15.0, -19.0, 1.50, 3.4},
};

/* Yamaçta duran bacanın dibi aşağı tarafta açıkta kalmasın diye toprağa giren pay. */
static const double GOMULU = 2.2;

static double govde_yaricapi(double y, double boy)
{
    /* Toprağın altında genişlemeye devam etmesin: komşu bacanın dibinden çıkardı. */
    return 0.34 + 0.46 * pow(1.0 - fmax(y, 0.0) / boy, 1.35);
}

/* yaricap ve y bacanın kendi ölçüsünde. Gövde ile şapka aynı pürüzü ve aynı eğikliği
 * paylaşıyor; ayrı olsalardı şapka gövdenin üstünden kayardı. */
static Vec3 baca_yuzeyi(const Baca *baca, double yaricap, double y, double v)
{
    const double aci = tur_acisi(v);
    const double tohum = 7.0 * (double)(baca - BACALAR);
    /* Gürültü açının kendisiyle değil çember üzerindeki noktayla okunuyor: 0 ile 360
     * derece aynı nokta olduğu için dikiş izi kalmıyor. */
    const double puruz = kat_gurultu(3.0 * cos(aci) + 23.0 + tohum,
                                     3.0 * sin(aci) + 23.0 + tohum + 2.6 * y) - 0.5;
    const double r = yaricap * (1.0 + 0.55 * puruz);
    const double egim_x = 0.10 * (gurultu(tohum, 1.0) - 0.5);
    const double egim_z = 0.10 * (gurultu(tohum, 2.0) - 0.5);
    return vec3(baca->x + baca->olcek * (r * cos(aci) + egim_x * y),
                kapadokya_arazi(baca->x, baca->z) + baca->olcek * y,
                baca->z + baca->olcek * (r * sin(aci) + egim_z * y));
}

static Vec3 govde_noktasi(const void *sekil, double u, double v)
{
    const Baca *baca = sekil;
    const double y = -GOMULU + u * (baca->boy + GOMULU);
    return baca_yuzeyi(baca, govde_yaricapi(y, baca->boy), y, v);
}

/* Peri bacasının şapkası: alttaki yumuşak tüfü yağmurdan koruyan sert kaya. */
static Vec3 sapka_noktasi(const void *sekil, double u, double v)
{
    const Baca *baca = sekil;
    /* İlk halka gövdenin içinde başlıyor; aradaki açıklık böylece görünmüyor. */
    if (u <= 0.0) {
        return baca_yuzeyi(baca, 0.20, baca->boy - 0.05, v);
    }
    const double yaricap = u >= 1.0 ? 0.0 : 0.62 * sqrt(1.0 - u * u);
    return baca_yuzeyi(baca, yaricap, baca->boy + 0.62 * u, v);
}

/* --- Balonlar --- */

typedef struct {
    /* Kumaşın alt ağzının yeri. */
    Vec3 yer;
    double olcek;
    Vec3 renk;
} Balon;

static const Balon BALONLAR[KAPADOKYA_BALON] = {
    {{-1.9, 3.3, -10.5}, 0.95, {0.75, 0.05, 0.04}}, {{2.6, 5.2, -14.0}, 1.00, {0.05, 0.20, 0.55}},
    {{5.6, 3.6, -12.0}, 0.75, {0.85, 0.45, 0.03}},  {{-5.6, 6.0, -16.0}, 1.00, {0.03, 0.40, 0.35}},
    {{0.4, 7.6, -22.0}, 1.00, {0.55, 0.05, 0.30}},  {{9.5, 7.4, -22.0}, 1.05, {0.80, 0.20, 0.03}},
    {{-10.5, 8.2, -24.0}, 1.00, {0.10, 0.10, 0.45}},
    {{-2.0, 8.7, -30.0}, 0.90, {0.70, 0.55, 0.05}},
};

/* 16 dilim, bir renkli bir beyaz. */
enum { DILIM = 16, DILIM_KARESI = 8, BALON_KATI = 48 };

static const double AGIZ_YARICAPI = 0.16;

/* u = 0 ağız, u = 1 tepe. */
static Vec3 balon_noktasi(const void *sekil, double u, double v)
{
    const Balon *balon = sekil;
    const double enlem = PI * u;
    double r = sin(enlem);
    if (u < 0.5) {
        /* Alt yarı küreden dar: sıcak hava yukarıda toplanır, kumaş ağza doğru incelir. */
        r = fmax(r * (0.55 + 0.45 * r), AGIZ_YARICAPI);
    }
    /* Dikişler ipe bağlıdır, aradaki kumaş basınçla dışarı şişer. */
    const double dilimde = fmod(v * DILIM, 1.0);
    r *= 1.0 + 0.045 * sin(PI * dilimde) * sin(enlem);
    if (u >= 1.0) {
        r = 0.0;
    }
    const double aci = tur_acisi(v);
    const Vec3 yerel = vec3(r * cos(aci), 1.25 * (1.0 - cos(enlem)), r * sin(aci));
    return vec3_topla(balon->yer, vec3_olcekle(yerel, balon->olcek));
}

static void balon_ekle(Dekor *dekor, int sira)
{
    const Balon *balon = &BALONLAR[sira];
    for (int dilim = 0; dilim < DILIM; ++dilim) {
        const int parca = dilim % 2 == 0 ? KAPADOKYA_KUMAS + sira : KAPADOKYA_BEYAZ;
        yuzey_ekle(&dekor->parcalar[parca], balon_noktasi, balon,
                   (YuzeyBolgesi){.nu = BALON_KATI,
                                  .nv = DILIM * DILIM_KARESI,
                                  .u_son = BALON_KATI,
                                  .v_ilk = dilim * DILIM_KARESI,
                                  .v_son = (dilim + 1) * DILIM_KARESI});
    }

    const double s = balon->olcek;
    const double yari = 0.13 * s;
    const double ust = balon->yer.y - 0.32 * s;
    UcgenDizisi *sepet = &dekor->parcalar[KAPADOKYA_SEPET];
    kutu_ekle(sepet, vec3(balon->yer.x, ust - 0.10 * s, balon->yer.z),
              vec3(yari, 0.10 * s, yari));
    for (int i = 0; i < 4; ++i) {
        const double x = i % 2 == 0 ? -1.0 : 1.0;
        const double z = i / 2 == 0 ? -1.0 : 1.0;
        /* İpler sepetin köşesinden ağzın çemberine çıkıyor. */
        const double agizda = AGIZ_YARICAPI * s * sqrt(0.5);
        cubuk_ekle(sepet, vec3(balon->yer.x + x * yari, ust, balon->yer.z + z * yari),
                   vec3(balon->yer.x + x * agizda, balon->yer.y, balon->yer.z + z * agizda),
                   0.008 * s);
    }
}

/* --- Sahne --- */

static void geometriyi_kur(Dekor *dekor)
{
    enum { ARAZI_DERIN = 380, ARAZI_EN = 760, BACA_CEVRE = 96, GOVDE_KATI = 80, SAPKA_KATI = 16 };
    yuzey_ekle(&dekor->parcalar[KAPADOKYA_ARAZI], arazi_noktasi, NULL,
               (YuzeyBolgesi){.nu = ARAZI_DERIN, .nv = ARAZI_EN, .u_son = ARAZI_DERIN,
                              .v_son = ARAZI_EN});
    for (size_t i = 0; i < sizeof BACALAR / sizeof BACALAR[0]; ++i) {
        yuzey_ekle(&dekor->parcalar[KAPADOKYA_KAYA], govde_noktasi, &BACALAR[i],
                   (YuzeyBolgesi){.nu = GOVDE_KATI, .nv = BACA_CEVRE, .u_son = GOVDE_KATI,
                                  .v_son = BACA_CEVRE});
        yuzey_ekle(&dekor->parcalar[KAPADOKYA_SAPKA], sapka_noktasi, &BACALAR[i],
                   (YuzeyBolgesi){.nu = SAPKA_KATI, .nv = BACA_CEVRE, .u_son = SAPKA_KATI,
                                  .v_son = BACA_CEVRE});
    }
    for (int i = 0; i < KAPADOKYA_BALON; ++i) {
        balon_ekle(dekor, i);
    }
}

static Vec3 parca_rengi(int parca)
{
    switch (parca) {
    case KAPADOKYA_ARAZI:
        return vec3(0.62, 0.42, 0.28);
    case KAPADOKYA_KAYA:
        return vec3(0.70, 0.50, 0.35);
    case KAPADOKYA_SAPKA:
        return vec3(0.30, 0.20, 0.15);
    case KAPADOKYA_SEPET:
        return vec3(0.25, 0.13, 0.06);
    case KAPADOKYA_BEYAZ:
        return vec3(0.85, 0.78, 0.66);
    default:
        return BALONLAR[parca - KAPADOKYA_KUMAS].renk;
    }
}

bool kapadokya_kur(Dekor *dekor)
{
    *dekor = (Dekor){0};
    geometriyi_kur(dekor);
    for (int i = 0; i < KAPADOKYA_PARCA; ++i) {
        dekor->malzemeler[i] = malzeme_mat(parca_rengi(i));
    }
    dekor->parca_sayisi = KAPADOKYA_PARCA;

    const Malzeme su = malzeme_parlak(vec3(0.03, 0.07, 0.09), 0.62);
    dekor->zemin = (SahneDuzlemi){.duzlem = {vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)},
                                  .malzeme_a = su,
                                  .malzeme_b = su,
                                  .kare_boyu = 1.0,
                                  .dalga = 0.028};
    dekor->hava = (Hava){.ufuk = vec3(1.30, 0.74, 0.40),
                         .tepe = vec3(0.10, 0.28, 0.72),
                         .gunes = vec3(1.0, 0.72, 0.45)};
    dekor->gunes_yonu = vec3(-0.75, 0.42, 0.55);
    dekor->gunes_gucu = 1.9;
    dekor->ortam = 0.35;
    dekor->kamera_konumu = KAMERA_KONUMU;
    dekor->kamera_hedefi = vec3(0.0, 1.75, -12.0);
    dekor->kamera_fov = 47.0;
    dekor->poz = -0.55;
    return dekor_tamamla(dekor);
}
