/* Path tracing'in iki ölçümü: gürültü örnek sayısıyla nasıl azalıyor ve sekme sınırı
 * ne kadar ışık kaybettiriyor. Proje klasöründen çalıştırılmalı. */
#include "cizim.h"
#include "ornek.h"
#include "rng.h"
#include "yol.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { GENISLIK = 160, YUKSEKLIK = 90, PIKSEL = GENISLIK * YUKSEKLIK };

/* piksel_rengi'nin aynısı, tek farkı tohuma eklenen sayı: aynı örnek sayısıyla birden çok
 * bağımsız görüntü gerekiyor, program ise bilerek hep aynı görüntüyü veriyor. */
static Vec3 piksel(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar, uint64_t ek,
                   int x, int y)
{
    Rng rng = rng_kur((uint64_t)y * (uint64_t)ayar->genislik + (uint64_t)x + ek);
    Vec3 toplam = vec3(0.0, 0.0, 0.0);
    for (int j = 0; j < ayar->izgara; ++j) {
        for (int i = 0; i < ayar->izgara; ++i) {
            const double u = (x + (i + rng_birim(&rng)) / ayar->izgara) / ayar->genislik;
            const double v = (y + (j + rng_birim(&rng)) / ayar->izgara) / ayar->yukseklik;
            toplam = vec3_topla(
                toplam, yol_rengi(sahne, kamera_isin(kamera, u, v), ayar->sekme, &rng));
        }
    }
    return vec3_olcekle(toplam, exp2(ayar->poz) / ((double)ayar->izgara * ayar->izgara));
}

static void ciz(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar, uint64_t ek,
                Vec3 *sonuc)
{
    for (int i = 0; i < PIKSEL; ++i) {
        sonuc[i] = piksel(sahne, kamera, ayar, ek, i % GENISLIK, i / GENISLIK);
    }
}

/* Yukarıdaki kopya programdan ayrışırsa ölçüm başka bir şeyi ölçmeye başlar. */
static bool kopya_gecerli(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar)
{
    for (int i = 0; i < PIKSEL; i += 97) {
        const int x = i % GENISLIK;
        const int y = i / GENISLIK;
        const Vec3 a = piksel(sahne, kamera, ayar, 0, x, y);
        const Vec3 b = piksel_rengi(sahne, kamera, ayar, x, y);
        if (a.x != b.x || a.y != b.y || a.z != b.z) {
            return false;
        }
    }
    return true;
}

static void gurultu(const Sahne *sahne, const Kamera *kamera, CizimAyari ayar)
{
    static Vec3 a[PIKSEL];
    static Vec3 b[PIKSEL];
    double onceki = 0.0;
    printf("%6s %10s %12s %9s\n", "ornek", "gurultu", "onceki/bu", "sure sn");
    for (ayar.izgara = 1; ayar.izgara <= 16; ayar.izgara *= 2) {
        const clock_t bas = clock();
        ciz(sahne, kamera, &ayar, 1ull << 40, a);
        ciz(sahne, kamera, &ayar, 2ull << 40, b);
        const double sure = (double)(clock() - bas) / CLOCKS_PER_SEC / 2.0;
        double kare = 0.0;
        for (int i = 0; i < PIKSEL; ++i) {
            kare += vec3_uzunluk_kare(vec3_cikar(a[i], b[i]));
        }
        /* İki bağımsız görüntünün farkı kullanılınca gürültüsüz bir referans gerekmiyor.
         * Farkın varyansı ikisininkinin toplamı olduğu için ikiye bölünüyor. */
        const double rms = sqrt(kare / (3.0 * PIKSEL) / 2.0);
        printf("%6d %10.4f ", ayar.izgara * ayar.izgara, rms);
        if (onceki > 0.0) {
            printf("%12.2f ", onceki / rms);
        } else {
            printf("%12s ", "-");
        }
        printf("%9.2f\n", sure);
        fflush(stdout);
        onceki = rms;
    }
}

/* Aynı ORNEK yolun, verilen sekme sınırıyla taşıdığı toplam ışık. */
static double toplam_isik(const Sahne *sahne, const Kamera *kamera, CizimAyari ayar, int sekme)
{
    enum { ORNEK = 16 };
    static Vec3 goruntu[PIKSEL];
    /* Her örnek kendi tohumundan başlıyor. Tek tohum paylaşılsaydı sınırda kesilen yol
     * daha az sayı harcar, ondan sonrakiler başka yollara dönüşür ve farka gürültü
     * karışırdı; şimdi fark yalnızca kesilen ışık. */
    ayar.izgara = 1;
    ayar.sekme = sekme;
    double toplam = 0.0;
    for (int n = 1; n <= ORNEK; ++n) {
        ciz(sahne, kamera, &ayar, (uint64_t)n << 40, goruntu);
        for (int i = 0; i < PIKSEL; ++i) {
            toplam += goruntu[i].x + goruntu[i].y + goruntu[i].z;
        }
    }
    return toplam;
}

static void sekme_kaybi(const Sahne *sahne, const Kamera *kamera, CizimAyari ayar)
{
    static const int SINIRLAR[] = {0, 1, 2, 4, 8, 16};
    const double tam = toplam_isik(sahne, kamera, ayar, 60);
    printf("\n%6s %14s\n", "sekme", "kaybolan isik");
    for (size_t i = 0; i < sizeof SINIRLAR / sizeof SINIRLAR[0]; ++i) {
        const double isik = toplam_isik(sahne, kamera, ayar, SINIRLAR[i]);
        printf("%6d %%%13.3f\n", SINIRLAR[i], 100.0 * (1.0 - isik / tam));
    }
}

int main(void)
{
    const CizimAyari ayar = {.genislik = GENISLIK,
                             .yukseklik = YUKSEKLIK,
                             .izgara = 2,
                             .sekme = 8,
                             .yontem = YONTEM_YOL,
                             .poz = -0.7,
                             .is_parcacigi = 1};
    Kamera kamera;
    Ornek ornek;
    if (!ornek_kamerasi(&kamera, (double)GENISLIK / YUKSEKLIK) || !ornek_kur(&ornek)) {
        return EXIT_FAILURE;
    }
    const bool tamam = kopya_gecerli(&ornek.sahne, &kamera, &ayar);
    if (tamam) {
        printf("ornek sahnesi, %dx%d, tek is parcacigi\n\n", GENISLIK, YUKSEKLIK);
        gurultu(&ornek.sahne, &kamera, ayar);
        sekme_kaybi(&ornek.sahne, &kamera, ayar);
    } else {
        fprintf(stderr, "HATA: olcumdeki piksel kodu programdakinden farkli\n");
    }
    ornek_birak(&ornek);
    return tamam ? EXIT_SUCCESS : EXIT_FAILURE;
}
