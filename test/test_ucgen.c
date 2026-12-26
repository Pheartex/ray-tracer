#include "kontrol.h"
#include "rng.h"
#include "ucgen.h"

#define TOLERANS 1e-12
#define SONSUZ ((double)INFINITY)

static Ucgen kur(Kontrol *k, Vec3 a, Vec3 b, Vec3 c)
{
    Ucgen ucgen = {0};
    KONTROL(k, ucgen_kur(&ucgen, a, b, c));
    return ucgen;
}

static Vec3 rastgele(Rng *rng, double sinir)
{
    const double x = rng_birim(rng);
    const double y = rng_birim(rng);
    const double z = rng_birim(rng);
    return vec3_olcekle(vec3(2.0 * x - 1.0, 2.0 * y - 1.0, 2.0 * z - 1.0), sinir);
}

static Isin noktaya(Vec3 kaynak, Vec3 hedef)
{
    return (Isin){kaynak, vec3_normalize(vec3_cikar(hedef, kaynak))};
}

static void kurulum(Kontrol *k)
{
    /* Saat yönünün tersine sıralanan köşelere bakan, normali kendine dönük görür. */
    const Vec3 a = vec3(0.0, 0.0, 0.0);
    const Vec3 b = vec3(2.0, 0.0, 0.0);
    const Vec3 c = vec3(0.0, 3.0, 0.0);
    KONTROL(k, vec3_uzunluk(vec3_cikar(kur(k, a, b, c).normal, vec3(0.0, 0.0, 1.0))) == 0.0);
    KONTROL(k, vec3_uzunluk(vec3_cikar(kur(k, a, c, b).normal, vec3(0.0, 0.0, -1.0))) == 0.0);

    /* Alanı olmayanlar: tek nokta, çakışan iki köşe, bir doğru üzerinde üç köşe. */
    Ucgen ucgen = kur(k, a, b, c);
    KONTROL(k, !ucgen_kur(&ucgen, a, a, a));
    KONTROL(k, !ucgen_kur(&ucgen, a, b, b));
    KONTROL(k, !ucgen_kur(&ucgen, a, b, a));
    KONTROL(k, !ucgen_kur(&ucgen, a, a, c));
    KONTROL(k, !ucgen_kur(&ucgen, vec3(1.0, 1.0, 1.0), vec3(2.0, 2.0, 2.0), vec3(5.0, 5.0, 5.0)));
    KONTROL(k, !ucgen_kur(&ucgen, a, b, vec3((double)NAN, 0.0, 0.0)));
    KONTROL(k, !ucgen_kur(&ucgen, a, vec3(1e200, 0.0, 0.0), vec3(0.0, 1e200, 0.0)));
    KONTROL(k, ucgen.normal.z == 1.0 && ucgen.b.x == 2.0);
}

static void icerisi_disarisi(Kontrol *k)
{
    /* Köşeleri (0,0), (4,0), (0,4) olan üçgenin her kenarının hemen iki yanı. */
    const struct {
        double x, y;
        bool icinde;
    } noktalar[] = {
        {1.0, 1.0, true},      {1.0, 1e-9, true},      {1.0, -1e-9, false},
        {1e-9, 1.0, true},     {-1e-9, 1.0, false},    {2.0, 2.0 - 1e-9, true},
        {2.0, 2.0 + 1e-9, false}, {3.9, 3.9, false},   {-1.0, -1.0, false},
        /* Kenar ve köşeler üçgene dahil. */
        {1.0, 0.0, true},      {0.0, 1.0, true},       {2.0, 2.0, true},
        {0.0, 0.0, true},      {4.0, 0.0, true},       {0.0, 4.0, true},
        {5.0, 0.0, false},     {0.0, -1.0, false},     {5.0, -1.0, false},
    };
    const Vec3 a = vec3(0.0, 0.0, -5.0);
    const Vec3 b = vec3(4.0, 0.0, -5.0);
    const Vec3 c = vec3(0.0, 4.0, -5.0);
    /* Sonuç köşelerin sırasına ve bakılan yüze bağlı olmamalı. */
    const Ucgen siralar[] = {kur(k, a, b, c), kur(k, b, c, a), kur(k, c, b, a)};
    for (size_t s = 0; s < 3; ++s) {
        for (size_t i = 0; i < sizeof noktalar / sizeof noktalar[0]; ++i) {
            const Isin onden = {vec3(noktalar[i].x, noktalar[i].y, 0.0), vec3(0.0, 0.0, -1.0)};
            const Isin arkadan = {vec3(noktalar[i].x, noktalar[i].y, -7.0), vec3(0.0, 0.0, 1.0)};
            double t = -1.0;
            KONTROL(k, ucgen_kesis(&siralar[s], onden, 0.0, SONSUZ, &t) == noktalar[i].icinde);
            KONTROL_YAKIN(k, t, noktalar[i].icinde ? 5.0 : -1.0, TOLERANS);
            t = -1.0;
            KONTROL(k, ucgen_kesis(&siralar[s], arkadan, 0.0, SONSUZ, &t) == noktalar[i].icinde);
            KONTROL_YAKIN(k, t, noktalar[i].icinde ? 2.0 : -1.0, TOLERANS);
        }
    }
}

static void aralik(Kontrol *k)
{
    const Ucgen ucgen =
        kur(k, vec3(-1.0, -1.0, -4.0), vec3(1.0, -1.0, -4.0), vec3(0.0, 1.0, -4.0));
    const Isin isin = {vec3(0.0, 0.0, 0.0), vec3(0.0, 0.0, -1.0)};
    double t = -1.0;
    KONTROL(k, !ucgen_kesis(&ucgen, isin, 0.0, 4.0, &t));
    KONTROL(k, !ucgen_kesis(&ucgen, isin, 4.0, SONSUZ, &t));
    KONTROL(k, t == -1.0);
    KONTROL(k, ucgen_kesis(&ucgen, isin, 3.999, 4.001, &t));
    KONTROL(k, t == 4.0);

    /* Üçgen ışının arkasında. */
    t = -1.0;
    KONTROL(k, !ucgen_kesis(&ucgen, (Isin){isin.kaynak, vec3(0.0, 0.0, 1.0)}, 0.0, SONSUZ, &t));

    /* Paralel ışınlar: biri üçgenin üstünden, biri tam düzleminin içinden geçiyor. */
    KONTROL(k, !ucgen_kesis(&ucgen, (Isin){isin.kaynak, vec3(1.0, 0.0, 0.0)}, 0.0, SONSUZ, &t));
    const Isin duzlemde = {vec3(-5.0, 0.0, -4.0), vec3(1.0, 0.0, 0.0)};
    KONTROL(k, !ucgen_kesis(&ucgen, duzlemde, 0.0, SONSUZ, &t));
    KONTROL(k, t == -1.0);

    const Isin bozuk = {isin.kaynak, vec3((double)NAN, 0.0, -1.0)};
    KONTROL(k, !ucgen_kesis(&ucgen, bozuk, 0.0, SONSUZ, &t));
}

/* Her konumda ve eğimde: nokta ağırlıklarla kurulur, ışın o noktaya yollanır. Beklenen
 * cevap ağırlıkların işaretinden, uzaklık iki nokta arasından bilinir. */
static void rastgele_ucgenler(Kontrol *k)
{
    enum { ADET = 20000 };
    Rng rng = rng_kur(10);
    int icerde = 0;
    int yanlis = 0;
    double en_buyuk_hata = 0.0;
    for (int i = 0; i < ADET; ++i) {
        const Vec3 a = rastgele(&rng, 3.0);
        const Vec3 b = rastgele(&rng, 3.0);
        const Vec3 c = rastgele(&rng, 3.0);
        const Vec3 kaynak = rastgele(&rng, 10.0);
        const double agirlik_b = 2.0 * rng_birim(&rng) - 0.5;
        const double agirlik_c = 2.0 * rng_birim(&rng) - 0.5;
        const double agirlik_a = 1.0 - agirlik_b - agirlik_c;
        const Vec3 b_ile_c = vec3_topla(vec3_olcekle(b, agirlik_b), vec3_olcekle(c, agirlik_c));
        const Vec3 hedef = vec3_topla(vec3_olcekle(a, agirlik_a), b_ile_c);

        Ucgen ucgen;
        if (!ucgen_kur(&ucgen, a, b, c)) {
            ++yanlis;
            continue;
        }
        const Isin isin = noktaya(kaynak, hedef);
        /* Neredeyse yandan bakışta ve kenarın kıl payı yanında cevabı yuvarlama
         * belirler; oralar bu testin konusu değil. */
        const double en_kucuk = fmin(agirlik_a, fmin(agirlik_b, agirlik_c));
        if (fabs(vec3_nokta(isin.yon, ucgen.normal)) < 1e-3 || fabs(en_kucuk) < 1e-6) {
            continue;
        }
        double t = -1.0;
        const bool carpti = ucgen_kesis(&ucgen, isin, 0.0, SONSUZ, &t);
        if (carpti != (en_kucuk > 0.0)) {
            ++yanlis;
        }
        if (carpti) {
            ++icerde;
            const double uzaklik = vec3_uzunluk(vec3_cikar(hedef, kaynak));
            en_buyuk_hata = fmax(en_buyuk_hata, fabs(t - uzaklik));
        }
    }
    KONTROL(k, icerde > ADET / 10);
    KONTROL(k, yanlis == 0);
    KONTROL(k, en_buyuk_hata < 1e-9);
}

/* Ortak kenara nişan alan hiçbir ışın iki üçgenin arasından kaçmamalı. Yuvarlama
 * ışını kenarın bir o yanına bir bu yanına düşürdüğü için çok sayıda ışın gerekiyor. */
static void ortak_kenar(Kontrol *k)
{
    enum { ADET = 200000 };
    Rng rng = rng_kur(11);
    int kacan = 0;
    int iki_kez = 0;
    for (int i = 0; i < ADET; ++i) {
        const Vec3 p = rastgele(&rng, 1.0);
        const Vec3 q = rastgele(&rng, 1.0);
        const Vec3 kaynak = vec3(0.0, 0.0, 10.0);
        const double s = 0.01 + 0.98 * rng_birim(&rng);
        const Isin isin = noktaya(kaynak, vec3_karistir(p, q, s));
        /* Üçüncü köşeler kenarın iki ayrı yanında olmalı: dörtgen katlanmasın. */
        const Vec3 yana = vec3_capraz(vec3_cikar(q, p), isin.yon);
        Ucgen bir;
        Ucgen iki;
        if (!ucgen_kur(&bir, p, q, vec3_topla(p, yana)) ||
            !ucgen_kur(&iki, q, p, vec3_cikar(q, yana))) {
            continue;
        }
        double t;
        const bool birinci = ucgen_kesis(&bir, isin, 0.0, SONSUZ, &t);
        const bool ikinci = ucgen_kesis(&iki, isin, 0.0, SONSUZ, &t);
        kacan += !birinci && !ikinci;
        iki_kez += birinci && ikinci;
    }
    KONTROL(k, kacan == 0);
    /* Işınlar kenara gerçekten bu kadar yakın mı? Değilse üstteki kontrol boş kalırdı. */
    KONTROL(k, iki_kez > 0);
}

/* Uzaktaki minik üçgenin belirgin biçimde yanından geçen ışın ona çarpmamalı; yuvarlama
 * hatası uzaklıkla büyürken üçgenin boyuyla küçülmüyorsa çarpmış görünür. */
static void uzaktaki_minik(Kontrol *k)
{
    enum { ADET = 20000 };
    Rng rng = rng_kur(13);
    int yanlis = 0;
    int isabet = 0;
    for (int i = 0; i < ADET; ++i) {
        const Vec3 a = rastgele(&rng, 1.0);
        Ucgen u;
        const Vec3 b = vec3_topla(a, rastgele(&rng, 1e-6));
        const Vec3 c = vec3_topla(a, rastgele(&rng, 1e-6));
        if (!ucgen_kur(&u, a, b, c)) {
            continue;
        }
        const Vec3 kaynak = vec3_topla(rastgele(&rng, 1.0), vec3(0.0, 0.0, 3000.0));
        const Isin yandan = noktaya(kaynak, vec3_topla(a, vec3(1e-4 * (1 + i % 100), 0.0, 0.0)));
        const Vec3 orta = vec3_olcekle(vec3_topla(u.a, vec3_topla(u.b, u.c)), 1.0 / 3.0);
        double t;
        yanlis += ucgen_kesis(&u, yandan, 0.0, SONSUZ, &t);
        isabet += ucgen_kesis(&u, noktaya(kaynak, orta), 0.0, SONSUZ, &t);
    }
    KONTROL(k, yanlis == 0);
    KONTROL(k, isabet > ADET * 99 / 100);
}

int main(void)
{
    Kontrol k = {0};
    kurulum(&k);
    icerisi_disarisi(&k);
    aralik(&k);
    rastgele_ucgenler(&k);
    ortak_kenar(&k);
    uzaktaki_minik(&k);
    return kontrol_bitir(&k, "ucgen");
}
