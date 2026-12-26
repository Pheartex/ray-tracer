#include "kontrol.h"
#include "vec3.h"

/* Sonucu ikilik tabanda tam ifade edilen işlemlerde tolerans yok; yuvarlama
 * yapanlarda birkaç ulp'lik pay var. */
#define TOLERANS 1e-12

static bool esit(Vec3 a, Vec3 b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

static void temel_islemler(Kontrol *k)
{
    const Vec3 a = vec3(1.0, 2.0, 3.0);
    const Vec3 b = vec3(4.0, -5.0, 6.0);

    KONTROL(k, esit(vec3_topla(a, b), vec3(5.0, -3.0, 9.0)));
    KONTROL(k, esit(vec3_cikar(a, b), vec3(-3.0, 7.0, -3.0)));
    KONTROL(k, esit(vec3_olcekle(a, -2.0), vec3(-2.0, -4.0, -6.0)));
    KONTROL(k, esit(vec3_topla(a, vec3_olcekle(a, -1.0)), vec3(0.0, 0.0, 0.0)));
    KONTROL(k, esit(vec3_carp(a, b), vec3(4.0, -10.0, 18.0)));
}

static void karistirma(Kontrol *k)
{
    const Vec3 a = vec3(0.1, 0.2, 0.3);
    const Vec3 b = vec3(0.7, -0.4, 1.3);

    /* Uçlar tam tutmalı: gökyüzünün tepe rengi yuvarlamayla kaymasın. */
    KONTROL(k, esit(vec3_karistir(a, b, 0.0), a));
    KONTROL(k, esit(vec3_karistir(a, b, 1.0), b));
    KONTROL(k, esit(vec3_karistir(vec3(0.0, 4.0, 8.0), vec3(4.0, 0.0, 8.0), 0.25),
                    vec3(1.0, 3.0, 8.0)));
}

static void nokta_carpim(Kontrol *k)
{
    const Vec3 a = vec3(1.0, 2.0, 3.0);
    const Vec3 b = vec3(4.0, -5.0, 6.0);

    KONTROL(k, vec3_nokta(a, b) == 12.0);
    KONTROL(k, vec3_nokta(a, b) == vec3_nokta(b, a));
    KONTROL(k, vec3_nokta(vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)) == 0.0);
}

static void capraz_carpim(Kontrol *k)
{
    const Vec3 x = vec3(1.0, 0.0, 0.0);
    const Vec3 y = vec3(0.0, 1.0, 0.0);
    const Vec3 z = vec3(0.0, 0.0, 1.0);

    /* Üç eksen birden: tek bileşendeki işaret hatası yalnızca birinde görünür. */
    KONTROL(k, esit(vec3_capraz(x, y), z));
    KONTROL(k, esit(vec3_capraz(y, z), x));
    KONTROL(k, esit(vec3_capraz(z, x), y));

    const Vec3 a = vec3(1.0, 2.0, 3.0);
    const Vec3 b = vec3(4.0, -5.0, 6.0);
    const Vec3 c = vec3_capraz(a, b);

    KONTROL(k, esit(c, vec3(27.0, 6.0, -13.0)));
    KONTROL(k, esit(vec3_capraz(b, a), vec3_olcekle(c, -1.0)));
    KONTROL(k, vec3_nokta(c, a) == 0.0);
    KONTROL(k, vec3_nokta(c, b) == 0.0);
    KONTROL(k, esit(vec3_capraz(a, vec3_olcekle(a, 2.0)), vec3(0.0, 0.0, 0.0)));
}

static void uzunluk_ve_normalize(Kontrol *k)
{
    const Vec3 a = vec3(3.0, 4.0, 12.0);

    KONTROL(k, vec3_uzunluk_kare(a) == 169.0);
    KONTROL(k, vec3_uzunluk(a) == 13.0);

    const Vec3 n = vec3_normalize(a);
    KONTROL_YAKIN(k, vec3_uzunluk(n), 1.0, TOLERANS);
    KONTROL_YAKIN(k, n.x, 3.0 / 13.0, TOLERANS);
    KONTROL_YAKIN(k, n.y, 4.0 / 13.0, TOLERANS);
    KONTROL_YAKIN(k, n.z, 12.0 / 13.0, TOLERANS);

    const Vec3 ters = vec3_normalize(vec3(0.0, -5.0, 0.0));
    KONTROL_YAKIN(k, ters.y, -1.0, TOLERANS);

    /* Sahne ölçeği ne olursa olsun birim uzunluk korunmalı. */
    KONTROL_YAKIN(k, vec3_uzunluk(vec3_normalize(vec3(1e-9, 2e-9, -1e-9))), 1.0, TOLERANS);
    KONTROL_YAKIN(k, vec3_uzunluk(vec3_normalize(vec3(1e9, 2e9, -1e9))), 1.0, TOLERANS);
}

static void yansima(Kontrol *k)
{
    const Vec3 yukari = vec3(0.0, 1.0, 0.0);

    /* Yüzeye paralel bileşen aynı kalır, dik bileşen ters döner. */
    KONTROL(k, esit(vec3_yansit(vec3(3.0, -4.0, 5.0), yukari), vec3(3.0, 4.0, 5.0)));
    KONTROL(k, esit(vec3_yansit(vec3(0.0, -1.0, 0.0), yukari), yukari));
    KONTROL(k, esit(vec3_yansit(vec3(1.0, 0.0, 0.0), yukari), vec3(1.0, 0.0, 0.0)));
    KONTROL(k, esit(vec3_yansit(vec3(3.0, -4.0, 5.0), vec3(0.0, -1.0, 0.0)),
                    vec3(3.0, 4.0, 5.0)));

    /* Eksenlere paralel olmayan normal: geliş açısı gidiş açısına eşit ve üç vektör
     * aynı düzlemde. */
    const Vec3 normal = vec3_normalize(vec3(1.0, 2.0, -0.5));
    const Vec3 gelen = vec3_normalize(vec3(0.3, -1.0, 0.8));
    const Vec3 giden = vec3_yansit(gelen, normal);
    KONTROL_YAKIN(k, vec3_nokta(giden, normal), -vec3_nokta(gelen, normal), TOLERANS);
    KONTROL_YAKIN(k, vec3_nokta(vec3_capraz(gelen, normal), giden), 0.0, TOLERANS);

    /* Yansıma yeniden normalize edilmiyor; uzunluk art arda sekmelerde kaymamalı. */
    Vec3 yon = gelen;
    for (int i = 0; i < 1000; ++i) {
        yon = vec3_yansit(yon, vec3_normalize(vec3(1.0, 0.01 * i, -0.5)));
    }
    KONTROL_YAKIN(k, vec3_uzunluk(yon), 1.0, TOLERANS);
}

static void kirilma(Kontrol *k)
{
    const Vec3 yukari = vec3(0.0, 1.0, 0.0);
    Vec3 giden = vec3(0.0, 0.0, 0.0);

    /* sin = 0.6, oran 4/3 ile 0.8 olur; 3-4-5 üçgeni sayesinde sonuç elle yazılı. */
    KONTROL(k, vec3_kir(vec3(0.6, -0.8, 0.0), yukari, 4.0 / 3.0, &giden));
    KONTROL_YAKIN(k, vec3_uzunluk(vec3_cikar(giden, vec3(0.8, -0.6, 0.0))), 0.0, TOLERANS);

    /* Dik gelen ışın sapmaz; iki ortam aynıysa hiçbir ışın sapmaz. */
    KONTROL(k, vec3_kir(vec3(0.0, -1.0, 0.0), yukari, 1.0 / 1.5, &giden));
    KONTROL_YAKIN(k, vec3_uzunluk(vec3_cikar(giden, vec3(0.0, -1.0, 0.0))), 0.0, TOLERANS);
    KONTROL(k, vec3_kir(vec3(0.6, -0.8, 0.0), yukari, 1.0, &giden));
    KONTROL_YAKIN(k, vec3_uzunluk(vec3_cikar(giden, vec3(0.6, -0.8, 0.0))), 0.0, TOLERANS);

    /* Eğik normalde Snell yasası, birim uzunluk, aynı düzlemde ve öbür yanda olma. */
    const Vec3 normal = vec3_normalize(vec3(1.0, 2.0, -0.5));
    const Vec3 gelen = vec3_normalize(vec3(0.3, -1.0, 0.8));
    const double oran = 1.0 / 1.5;
    KONTROL(k, vec3_kir(gelen, normal, oran, &giden));
    const Vec3 gelen_sinus = vec3_capraz(gelen, normal);
    const Vec3 giden_sinus = vec3_capraz(giden, normal);
    KONTROL_YAKIN(k, vec3_uzunluk(vec3_cikar(giden_sinus, vec3_olcekle(gelen_sinus, oran))), 0.0,
                  TOLERANS);
    KONTROL_YAKIN(k, vec3_uzunluk(giden), 1.0, TOLERANS);
    KONTROL(k, vec3_nokta(giden, normal) < 0.0);

    /* Işık yolu tersinirdir: geri gönderilen ışın geldiği yönde çıkar. */
    Vec3 geri = vec3(0.0, 0.0, 0.0);
    KONTROL(k, vec3_kir(vec3_olcekle(giden, -1.0), vec3_olcekle(normal, -1.0), 1.5, &geri));
    KONTROL_YAKIN(k, vec3_uzunluk(vec3_topla(geri, gelen)), 0.0, TOLERANS);
}

static void tam_ic_yansima(Kontrol *k)
{
    /* Camdan havaya sınır açının sinüsü 1/1.5; iki yanında sonuç değişmeli. */
    const Vec3 yukari = vec3(0.0, 1.0, 0.0);
    const double sinir = 1.0 / 1.5;
    const double altta = sinir - 1e-9;
    const double ustte = sinir + 1e-9;
    Vec3 giden = vec3(7.0, 7.0, 7.0);
    KONTROL(k, !vec3_kir(vec3(ustte, -sqrt(1.0 - ustte * ustte), 0.0), yukari, 1.5, &giden));
    KONTROL(k, esit(giden, vec3(7.0, 7.0, 7.0)));
    KONTROL(k, vec3_kir(vec3(altta, -sqrt(1.0 - altta * altta), 0.0), yukari, 1.5, &giden));
    KONTROL_YAKIN(k, giden.x, 1.0, 1e-8);

    /* Havadan cama girerken tam yansıma hiç olmaz. */
    KONTROL(k, vec3_kir(vec3_normalize(vec3(1.0, -1e-6, 0.0)), yukari, 1.0 / 1.5, &giden));
}

int main(void)
{
    Kontrol k = {0};
    temel_islemler(&k);
    karistirma(&k);
    nokta_carpim(&k);
    capraz_carpim(&k);
    uzunluk_ve_normalize(&k);
    yansima(&k);
    kirilma(&k);
    tam_ic_yansima(&k);
    return kontrol_bitir(&k, "vec3");
}
