#include "kapadokya.h"
#include "kontrol.h"

#include <stdlib.h>

/* Üçgenin üç köşesi peş peşe duruyor. */
static const Vec3 *kose(const UcgenDizisi *d, size_t i)
{
    return &(&d->ucgenler[i / 3].a)[i % 3];
}

static void arazi(Kontrol *k, const Dekor *kap)
{
    /* Ağın kameraya yakın kenarı suyun altında kalmalı, yoksa kesik kenarı görünür.
     * Yan ve arka kenarlar kadrajın dışında ya da tepelerin arkasında. */
    const UcgenDizisi *d = &kap->parcalar[KAPADOKYA_ARAZI];
    double en_on = -1e9;
    for (size_t i = 0; i < d->sayi * 3; ++i) {
        en_on = fmax(en_on, kose(d, i)->z);
    }
    int suyun_ustunde = 0;
    int on_kenar = 0;
    int kayik = 0;
    for (size_t i = 0; i < d->sayi * 3; ++i) {
        const Vec3 *v = kose(d, i);
        if (v->z > en_on - 1e-9) {
            ++on_kenar;
            suyun_ustunde += v->y > -0.1;
        }
        kayik += v->y != kapadokya_arazi(v->x, v->z);
    }
    KONTROL(k, on_kenar > 100);
    KONTROL(k, suyun_ustunde == 0);
    KONTROL(k, kayik == 0);

    /* Kıyı çizgisinde uçurum yok: yükseklik her yerde sürekli. */
    double en_buyuk_adim = 0.0;
    for (int i = -40; i <= 40; ++i) {
        for (double z = -20.0; z < -7.0; z += 0.01) {
            en_buyuk_adim = fmax(en_buyuk_adim, fabs(kapadokya_arazi(0.3 * i, z + 0.01) -
                                                     kapadokya_arazi(0.3 * i, z)));
        }
    }
    KONTROL(k, en_buyuk_adim < 0.06);
}

/* Açık bir uç, yalnızca tek üçgene ait kenarlardan oluşur. Gövdenin iki açık ucu var:
 * alttaki toprağın altında, üstteki şapkanın içinde olmalı. Arada kalan bir açık kenar,
 * havada duran bir baca demektir. */
typedef struct {
    Vec3 az, cok;
} Kenar;

static int vec3_sirala(const Vec3 *a, const Vec3 *b)
{
    if (a->x != b->x) {
        return a->x < b->x ? -1 : 1;
    }
    if (a->y != b->y) {
        return a->y < b->y ? -1 : 1;
    }
    return (a->z > b->z) - (a->z < b->z);
}

static int kenar_sirala(const void *a, const void *b)
{
    const Kenar *p = a;
    const Kenar *q = b;
    const int az = vec3_sirala(&p->az, &q->az);
    return az != 0 ? az : vec3_sirala(&p->cok, &q->cok);
}

static void bacalar_oturuyor(Kontrol *k, const Dekor *kap)
{
    const UcgenDizisi *d = &kap->parcalar[KAPADOKYA_KAYA];
    const size_t sayi = d->sayi * 3;
    Kenar *kenarlar = malloc(sayi * sizeof *kenarlar);
    KONTROL(k, kenarlar != NULL);
    if (kenarlar == NULL) {
        return;
    }
    for (size_t i = 0; i < sayi; ++i) {
        const Vec3 *a = kose(d, i);
        const Vec3 *b = kose(d, i % 3 == 2 ? i - 2 : i + 1);
        const bool sirali = vec3_sirala(a, b) < 0;
        kenarlar[i] = (Kenar){sirali ? *a : *b, sirali ? *b : *a};
    }
    qsort(kenarlar, sayi, sizeof *kenarlar, kenar_sirala);

    int gomulu = 0;
    int sapkada = 0;
    int acikta = 0;
    for (size_t i = 0; i < sayi;) {
        size_t son = i + 1;
        while (son < sayi && kenar_sirala(&kenarlar[i], &kenarlar[son]) == 0) {
            ++son;
        }
        if (son - i == 1) {
            const Vec3 v = kenarlar[i].az;
            const Isin yukari = {v, vec3(0.0, 1.0, 0.0)};
            if (v.y < kapadokya_arazi(v.x, v.z)) {
                ++gomulu;
            } else if (bvh_engel_var(&kap->agaclar[KAPADOKYA_SAPKA], yukari, 0.0, 1.5)) {
                ++sapkada;
            } else {
                ++acikta;
            }
        }
        i = son;
    }
    free(kenarlar);
    KONTROL(k, gomulu > 0);
    KONTROL(k, sapkada == gomulu);
    KONTROL(k, acikta == 0);
}

static void balonlar(Kontrol *k, const Dekor *kap)
{
    Vec3 merkezler[KAPADOKYA_BALON];
    double yaricaplar[KAPADOKYA_BALON];
    for (int b = 0; b < KAPADOKYA_BALON; ++b) {
        const UcgenDizisi *d = &kap->parcalar[KAPADOKYA_KUMAS + b];
        Vec3 az = vec3(1e9, 1e9, 1e9);
        Vec3 cok = vec3(-1e9, -1e9, -1e9);
        for (size_t i = 0; i < d->sayi * 3; ++i) {
            const Vec3 *v = kose(d, i);
            az = vec3(fmin(az.x, v->x), fmin(az.y, v->y), fmin(az.z, v->z));
            cok = vec3(fmax(cok.x, v->x), fmax(cok.y, v->y), fmax(cok.z, v->z));
        }
        merkezler[b] = vec3_olcekle(vec3_topla(az, cok), 0.5);
        yaricaplar[b] = 0.5 * fmax(cok.y - az.y, cok.x - az.x);
    }
    for (int a = 0; a < KAPADOKYA_BALON; ++a) {
        for (int b = a + 1; b < KAPADOKYA_BALON; ++b) {
            KONTROL(k, vec3_uzunluk(vec3_cikar(merkezler[a], merkezler[b])) >
                           yaricaplar[a] + yaricaplar[b]);
        }
    }

    /* Hiçbir sepet toprağa ya da suya değmiyor. */
    const UcgenDizisi *sepet = &kap->parcalar[KAPADOKYA_SEPET];
    double en_alcak = 1e9;
    for (size_t i = 0; i < sepet->sayi * 3; ++i) {
        const Vec3 *v = kose(sepet, i);
        en_alcak = fmin(en_alcak, v->y - fmax(kapadokya_arazi(v->x, v->z), 0.0));
    }
    KONTROL(k, en_alcak > 0.3);
    KONTROL(k, sepet->sayi == KAPADOKYA_BALON * (12 + 4 * 8));

    /* Balonlar bacalara ve araziye girmiyor: kumaşın her köşesinden bir ışın, kumaşın
     * normali boyunca kısa bir yol gidiyor. */
    int carpan = 0;
    for (int m = KAPADOKYA_BEYAZ; m < KAPADOKYA_PARCA; ++m) {
        const UcgenDizisi *d = &kap->parcalar[m];
        for (size_t i = 0; i < d->sayi; i += 7) {
            const Isin isin = {d->ucgenler[i].a, d->ucgenler[i].normal};
            carpan += bvh_engel_var(&kap->agaclar[KAPADOKYA_ARAZI], isin, 0.0, 0.2) ||
                      bvh_engel_var(&kap->agaclar[KAPADOKYA_KAYA], isin, 0.0, 0.2) ||
                      bvh_engel_var(&kap->agaclar[KAPADOKYA_SAPKA], isin, 0.0, 0.2);
        }
    }
    KONTROL(k, carpan == 0);
}

int main(void)
{
    Kontrol k = {0};
    static Dekor kap;
    KONTROL(&k, kapadokya_kur(&kap));
    for (int i = 0; i < KAPADOKYA_PARCA; ++i) {
        KONTROL(&k, kap.parcalar[i].sayi > 0);
        KONTROL(&k, kap.modeller[i].bvh == &kap.agaclar[i]);
    }
    KONTROL_YAKIN(&k, vec3_uzunluk(kap.sahne.gunes_yonu), 1.0, 1e-12);

    Kamera kamera;
    KONTROL(&k, dekor_kamerasi(&kap, &kamera, 16.0 / 9.0));

    arazi(&k, &kap);
    bacalar_oturuyor(&k, &kap);
    balonlar(&k, &kap);

    dekor_birak(&kap);
    KONTROL(&k, kap.parcalar[0].ucgenler == NULL && kap.agaclar[0].dugumler == NULL);
    dekor_birak(&kap);
    return kontrol_bitir(&k, "kapadokya");
}
