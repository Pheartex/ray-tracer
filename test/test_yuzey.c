#include "kontrol.h"
#include "yuzey.h"

/* Yarıçapı 1 olan küre; u kutuptan kutba, v çevrede. */
static Vec3 kure_noktasi(const void *sekil, double u, double v)
{
    (void)sekil;
    const double enlem = PI * u;
    const double boylam = v >= 1.0 ? 0.0 : 2.0 * PI * v;
    const double r = u <= 0.0 || u >= 1.0 ? 0.0 : sin(enlem);
    return vec3(r * cos(boylam), -cos(enlem), r * sin(boylam));
}

static bool ayni(Vec3 a, Vec3 b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

/* Kapalı bir cisimde her kenar tam bir kez ters yönde de geçer. Köşeler bit bit
 * karşılaştırılıyor: kıl payı kayık bir köşe, ışığın sızdığı bir yarıktır. */
static int essiz_kenar(const UcgenDizisi *d)
{
    int essiz = 0;
    for (size_t i = 0; i < d->sayi * 3; ++i) {
        const Vec3 *u = &d->ucgenler[i / 3].a;
        const Vec3 a = u[i % 3];
        const Vec3 b = u[(i + 1) % 3];
        int es = 0;
        for (size_t j = 0; j < d->sayi * 3; ++j) {
            const Vec3 *w = &d->ucgenler[j / 3].a;
            es += ayni(a, w[(j + 1) % 3]) && ayni(b, w[j % 3]);
        }
        essiz += es != 1;
    }
    return essiz;
}

static int iceri_bakan(const UcgenDizisi *d, Vec3 merkez)
{
    int sayi = 0;
    for (size_t i = 0; i < d->sayi; ++i) {
        const Ucgen *u = &d->ucgenler[i];
        sayi += vec3_nokta(u->normal, vec3_cikar(u->a, merkez)) <= 0.0;
    }
    return sayi;
}

int main(void)
{
    Kontrol k = {0};
    enum { NU = 10, NV = 16 };

    /* Parça parça eklenen küre tek seferde eklenenle aynı ve kapalı. Kutuplarda her
     * karenin bir üçgeni alansız kalır ve atılır. */
    UcgenDizisi kure = {0};
    for (int dilim = 0; dilim < 4; ++dilim) {
        const YuzeyBolgesi ust = {NU, NV, 0, 3, dilim * 4, dilim * 4 + 4};
        const YuzeyBolgesi alt = {NU, NV, 3, NU, dilim * 4, dilim * 4 + 4};
        yuzey_ekle(&kure, kure_noktasi, NULL, ust);
        yuzey_ekle(&kure, kure_noktasi, NULL, alt);
    }
    KONTROL(&k, !kure.bellek_yok);
    KONTROL(&k, kure.sayi == (size_t)(2 * NU * NV - 2 * NV));
    KONTROL(&k, essiz_kenar(&kure) == 0);
    /* u yukarı, v çevrede arttığı için du x dv dışarı bakar. */
    KONTROL(&k, iceri_bakan(&kure, vec3(0.0, 0.0, 0.0)) == 0);
    ucgen_dizisi_birak(&kure);
    KONTROL(&k, kure.ucgenler == NULL && kure.sayi == 0);

    const Vec3 merkez = vec3(3.0, -2.0, 5.0);
    UcgenDizisi kutu = {0};
    kutu_ekle(&kutu, merkez, vec3(1.0, 2.0, 0.5));
    KONTROL(&k, kutu.sayi == 12);
    KONTROL(&k, essiz_kenar(&kutu) == 0);
    KONTROL(&k, iceri_bakan(&kutu, merkez) == 0);
    double alan = 0.0;
    for (size_t i = 0; i < kutu.sayi; ++i) {
        const Ucgen *u = &kutu.ucgenler[i];
        alan += vec3_uzunluk(vec3_capraz(vec3_cikar(u->b, u->a), vec3_cikar(u->c, u->a))) / 2.0;
    }
    KONTROL_YAKIN(&k, alan, 2.0 * (2.0 * 4.0 + 2.0 * 1.0 + 4.0 * 1.0), 1e-12);
    ucgen_dizisi_birak(&kutu);

    /* Eksenlere paralel çubuklar dahil: yardımcı eksen çubuğa paralel seçilirse
     * normalize sıfır vektörle durur. */
    const Vec3 uclar[] = {{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0},  {0.0, 0.0, 1.0},
                          {1.0, 1.0, 1.0}, {-3.0, 0.1, 0.0}, {0.6, -0.8, 0.0}};
    for (int i = 0; i < 6; ++i) {
        const Vec3 a = vec3(1.0, 2.0, 3.0);
        const Vec3 b = vec3_topla(a, uclar[i]);
        const Vec3 yon = vec3_normalize(uclar[i]);
        UcgenDizisi cubuk = {0};
        cubuk_ekle(&cubuk, a, b, 0.01);
        KONTROL(&k, cubuk.sayi == 8);
        int bozuk = 0;
        for (size_t j = 0; j < cubuk.sayi * 3; ++j) {
            const Vec3 fark = vec3_cikar((&cubuk.ucgenler[j / 3].a)[j % 3], a);
            const double boyuna = vec3_nokta(fark, yon);
            const double enine = vec3_uzunluk(vec3_cikar(fark, vec3_olcekle(yon, boyuna)));
            const double uzunluk = vec3_uzunluk(uclar[i]);
            bozuk += !(fabs(enine - 0.01 * sqrt(2.0)) <= 1e-12) ||
                     !(fabs(boyuna) <= 1e-12 || fabs(boyuna - uzunluk) <= 1e-12);
        }
        KONTROL(&k, bozuk == 0);
        KONTROL(&k, iceri_bakan(&cubuk, vec3_topla(a, vec3_olcekle(uclar[i], 0.5))) == 0);
        ucgen_dizisi_birak(&cubuk);
    }
    return kontrol_bitir(&k, "yuzey");
}
