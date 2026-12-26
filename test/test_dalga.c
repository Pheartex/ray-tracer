#include "dalga.h"
#include "kontrol.h"
#include "rng.h"

static const Vec3 YUKARI = {0.0, 1.0, 0.0};

/* Suya inen, suyla aci_derece açı yapan ışın yönü. */
static Vec3 inen(double aci_derece, double donus)
{
    const double aci = aci_derece * PI / 180.0;
    return vec3(cos(aci) * cos(donus), -sin(aci), cos(aci) * sin(donus));
}

static void yansima_ustte(Kontrol *k)
{
    /* Suyun altına giden yansıma, suyun içindeki araziyi ya da ufkun altını gösterirdi.
     * En zor durum neredeyse yatay ışın; şiddet bilerek gerçekçi olandan çok büyük. */
    const double siddetler[] = {0.01, 0.1, 1.0, 10.0};
    const double acilar[] = {90.0, 45.0, 10.0, 1.0, 0.1, 1e-3, 1e-6};
    Rng rng = rng_kur(1);
    int altta = 0;
    int boyu_bozuk = 0;
    int egimi_asan = 0;
    for (int i = 0; i < 28000; ++i) {
        const double siddet = siddetler[i % 4];
        const Vec3 gelen = inen(acilar[i / 4 % 7], 2.0 * PI * rng_birim(&rng));
        const Vec3 nokta = vec3(100.0 * rng_birim(&rng) - 50.0, 0.0,
                                100.0 * rng_birim(&rng) - 50.0);
        const Vec3 normal = dalga_normali(YUKARI, nokta, gelen, siddet);
        altta += !(vec3_yansit(gelen, normal).y > 0.0);
        boyu_bozuk += !(fabs(vec3_uzunluk(normal) - 1.0) <= 1e-12);
        egimi_asan += !(hypot(normal.x, normal.z) / normal.y <= siddet * (1.0 + 1e-12));
    }
    KONTROL(k, altta == 0);
    KONTROL(k, boyu_bozuk == 0);
    KONTROL(k, egimi_asan == 0);
}

static void bicim(Kontrol *k)
{
    const Vec3 gelen = inen(60.0, 1.0);
    /* Şiddet 0: durgun su, normal hiç değişmez. */
    const Vec3 durgun = dalga_normali(YUKARI, vec3(3.0, 0.0, -7.0), gelen, 0.0);
    KONTROL(k, durgun.x == 0.0 && durgun.y == 1.0 && durgun.z == 0.0);

    /* Aynı nokta aynı normali verir; iş parçacığından ve sıradan bağımsızlık buna bağlı.
     * Eğimlerin ortalaması 0 olmalı, yoksa bütün göl bir yana yatık yansıtırdı. */
    Rng rng = rng_kur(2);
    double toplam_x = 0.0;
    double toplam_z = 0.0;
    double en_cok = 0.0;
    int farkli = 0;
    enum { ADET = 20000 };
    for (int i = 0; i < ADET; ++i) {
        const Vec3 nokta = vec3(200.0 * rng_birim(&rng), 0.0, 200.0 * rng_birim(&rng));
        const Vec3 a = dalga_normali(YUKARI, nokta, gelen, 0.05);
        const Vec3 b = dalga_normali(YUKARI, nokta, gelen, 0.05);
        farkli += a.x != b.x || a.y != b.y || a.z != b.z;
        toplam_x += a.x;
        toplam_z += a.z;
        en_cok = fmax(en_cok, hypot(a.x, a.z));
    }
    KONTROL(k, farkli == 0);
    KONTROL_YAKIN(k, toplam_x / ADET, 0.0, 0.001);
    KONTROL_YAKIN(k, toplam_z / ADET, 0.0, 0.001);
    /* Şiddet gerçekten kullanılıyor: en dik yer sınırın yarısını geçmeli. */
    KONTROL(k, en_cok > 0.025);
}

int main(void)
{
    Kontrol k = {0};
    yansima_ustte(&k);
    bicim(&k);
    return kontrol_bitir(&k, "dalga");
}
