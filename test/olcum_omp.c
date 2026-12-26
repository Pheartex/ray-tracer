/* Aynı görüntüyü 1, 2, 3 ve 4 iş parçacığıyla çizip hızlanmayı ölçer. */
#include "bvh.h"
#include "cizim.h"
#include "yonca.h"

#include <omp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { GENISLIK = 320, YUKSEKLIK = 180, IZGARA = 8, TUR = 3, BAYT = GENISLIK * YUKSEKLIK * 3 };

int main(void)
{
    size_t sayi = 0;
    Ucgen *ucgenler = yonca_kur(320, 96, &sayi);
    Bvh bvh = {0};
    if (ucgenler == NULL || !bvh_kur(&bvh, ucgenler, sayi)) {
        fprintf(stderr, "HATA: bellek yetmedi\n");
        free(ucgenler);
        return EXIT_FAILURE;
    }

    const SahneDuzlemi zemin = {
        .duzlem = {vec3(0.0, -1.0, 0.0), vec3(0.0, 1.0, 0.0)},
        .malzeme_a = malzeme_parlak(vec3(0.80, 0.80, 0.80), 0.10),
        .malzeme_b = malzeme_parlak(vec3(0.05, 0.05, 0.06), 0.10),
        .kare_boyu = 1.0,
    };
    const SahneModeli model = {.ucgenler = ucgenler,
                               .ucgen_sayisi = sayi,
                               .bvh = &bvh,
                               .malzeme = malzeme_parlak(vec3(0.85, 0.30, 0.05), 0.12)};
    const Sahne sahne = {.duzlemler = &zemin,
                         .duzlem_sayisi = 1,
                         .modeller = &model,
                         .model_sayisi = 1,
                         .gunes_yonu = vec3_normalize(vec3(-0.6, 1.0, 0.5)),
                         .gunes_gucu = 0.8};
    CizimAyari ayar = {.genislik = GENISLIK,
                       .yukseklik = YUKSEKLIK,
                       .izgara = IZGARA,
                       .sekme = 8,
                       .yontem = YONTEM_YOL,
                       .poz = -0.7};
    Kamera kamera;
    bool tamam = kamera_kur(&kamera, vec3(0.0, 1.3, 0.8), vec3(0.0, 0.45, -5.5),
                            vec3(0.0, 1.0, 0.0), 38.0, (double)GENISLIK / YUKSEKLIK);

    /* Sayılar arka arkaya değil dönüşümlü ölçülüyor: işlemci ısınıp yavaşlarsa bu
     * yalnızca en son ölçülen sayıyı etkilemesin. En kısa süre alınıyor; başka
     * programların araya girmesi süreyi ancak uzatabilir. */
    static uint8_t goruntuler[EN_COK_IS_PARCACIGI][BAYT];
    double sureler[EN_COK_IS_PARCACIGI];
    for (int tur = 0; tur < TUR && tamam; ++tur) {
        for (int i = 0; i < EN_COK_IS_PARCACIGI; ++i) {
            ayar.is_parcacigi = i + 1;
            /* clock() bazı sistemlerde bütün iş parçacıklarının işlemci süresini toplar;
             * burada duvar saati gerekli. */
            const double bas = omp_get_wtime();
            goruntu_ciz(&sahne, &kamera, &ayar, goruntuler[i]);
            const double sure = omp_get_wtime() - bas;
            if (tur == 0 || sure < sureler[i]) {
                sureler[i] = sure;
            }
        }
    }

    if (tamam) {
        printf("%dx%d, path tracing, piksel basina %d ornek, %d ucgen, %d turun en kisasi\n\n",
               GENISLIK, YUKSEKLIK, IZGARA * IZGARA, (int)sayi, TUR);
        printf("%12s %9s %9s %7s %12s\n", "is parcacigi", "sure sn", "hizlanma", "verim",
               "farkli bayt");
        for (int i = 0; i < EN_COK_IS_PARCACIGI; ++i) {
            int farkli = 0;
            for (int b = 0; b < BAYT; ++b) {
                farkli += goruntuler[i][b] != goruntuler[0][b];
            }
            const double kat = sureler[0] / sureler[i];
            printf("%12d %9.3f %9.2f %%%6.0f %12d\n", i + 1, sureler[i], kat,
                   100.0 * kat / (i + 1), farkli);
            tamam = tamam && farkli == 0;
        }
    }
    bvh_birak(&bvh);
    free(ucgenler);
    return tamam ? EXIT_SUCCESS : EXIT_FAILURE;
}
