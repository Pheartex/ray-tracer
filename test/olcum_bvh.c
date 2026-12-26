/* BVH'nin kazancını ölçer: aynı biçim giderek ince üçgenlere bölünür, her biri ağaçla ve
 * ağaçsız çizilir. Sonda en ince modelin path tracing görüntüsü yazılır.
 *
 * Kullanım: olcum_bvh [izgara]   (son görüntüde piksel başına izgara * izgara örnek) */
#include "bmp.h"
#include "bvh.h"
#include "cizim.h"
#include "yonca.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { OLCUM_GENISLIK = 160, OLCUM_YUKSEKLIK = 90, GENISLIK = 320, YUKSEKLIK = 180 };

static double saniye(clock_t bas)
{
    return (double)(clock() - bas) / CLOCKS_PER_SEC;
}

/* Bir görüntünün süresi. Saat milisaniye duyarlı; kısa işler toplam süre yeterince
 * uzayana kadar tekrarlanıp ortalaması alınıyor. */
static double sure_olc(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar,
                       Vec3 *pikseller)
{
    int tekrar = 0;
    const clock_t bas = clock();
    do {
        for (int y = 0; y < ayar->yukseklik; ++y) {
            for (int x = 0; x < ayar->genislik; ++x) {
                pikseller[y * ayar->genislik + x] = piksel_rengi(sahne, kamera, ayar, x, y);
            }
        }
        ++tekrar;
    } while (saniye(bas) < 0.3);
    return saniye(bas) / tekrar;
}

static bool goruntu_yaz(const Sahne *sahne, const Kamera *kamera, int izgara)
{
    const char *yol = "build/olcum_bvh.bmp";
    const CizimAyari ayar = {.genislik = GENISLIK,
                             .yukseklik = YUKSEKLIK,
                             .izgara = izgara,
                             .sekme = 8,
                             .yontem = YONTEM_YOL,
                             .poz = -0.7,
                             .is_parcacigi = 1};
    static uint8_t rgb[GENISLIK * YUKSEKLIK * 3];
    const clock_t bas = clock();
    goruntu_ciz(sahne, kamera, &ayar, rgb);
    printf("\npath tracing, %dx%d, %d ornek: %.1f sn -> %s\n", GENISLIK, YUKSEKLIK,
           izgara * izgara, saniye(bas), yol);
    return bmp_yaz(yol, GENISLIK, YUKSEKLIK, rgb) == BMP_TAMAM;
}

int main(int argc, char **argv)
{
    const int izgara = argc > 1 ? (int)strtol(argv[1], NULL, 10) : 4;
    if (izgara < 1 || izgara > 16) {
        fprintf(stderr, "Kullanim: olcum_bvh [izgara 1-16]\n");
        return EXIT_FAILURE;
    }

    Kamera kamera;
    if (!kamera_kur(&kamera, vec3(0.0, 1.3, 0.8), vec3(0.0, 0.45, -5.5), vec3(0.0, 1.0, 0.0), 38.0,
                    (double)GENISLIK / YUKSEKLIK)) {
        return EXIT_FAILURE;
    }
    const CizimAyari ayar = {
        .genislik = OLCUM_GENISLIK, .yukseklik = OLCUM_YUKSEKLIK, .izgara = 1, .sekme = 8};
    const SahneDuzlemi zemin = {
        .duzlem = {vec3(0.0, -1.0, 0.0), vec3(0.0, 1.0, 0.0)},
        .malzeme_a = malzeme_parlak(vec3(0.80, 0.80, 0.80), 0.10),
        .malzeme_b = malzeme_parlak(vec3(0.05, 0.05, 0.06), 0.10),
        .kare_boyu = 1.0,
    };

    static Vec3 agacli[OLCUM_GENISLIK * OLCUM_YUKSEKLIK];
    static Vec3 agacsiz[OLCUM_GENISLIK * OLCUM_YUKSEKLIK];
    printf("%dx%d, hizli yontem, piksel basina 1 ornek, tek is parcacigi\n\n", OLCUM_GENISLIK,
           OLCUM_YUKSEKLIK);
    printf("%8s %8s %10s %12s %10s %8s %14s\n", "ucgen", "dugum", "kurma ms", "tek tek ms",
           "BVH ms", "kat", "farkli piksel");

    static const int bolmeler[][2] = {{20, 6}, {40, 12}, {80, 24}, {160, 48}, {320, 96}};
    enum { ADIM = sizeof bolmeler / sizeof bolmeler[0] };
    bool tamam = true;
    for (int i = 0; i < ADIM && tamam; ++i) {
        size_t sayi = 0;
        Ucgen *ucgenler = yonca_kur(bolmeler[i][0], bolmeler[i][1], &sayi);
        Bvh bvh = {0};
        const clock_t bas = clock();
        if (ucgenler == NULL || !bvh_kur(&bvh, ucgenler, sayi)) {
            fprintf(stderr, "HATA: bellek yetmedi\n");
            free(ucgenler);
            return EXIT_FAILURE;
        }
        const double kurma = saniye(bas);

        SahneModeli model = {.ucgenler = ucgenler,
                             .ucgen_sayisi = sayi,
                             .malzeme = malzeme_parlak(vec3(0.85, 0.30, 0.05), 0.12)};
        const Sahne sahne = {.duzlemler = &zemin,
                             .duzlem_sayisi = 1,
                             .modeller = &model,
                             .model_sayisi = 1,
                             .gunes_yonu = vec3_normalize(vec3(-0.6, 1.0, 0.5)),
                             .gunes_gucu = 0.8,
                             .ortam = 0.2};
        const double yavas = sure_olc(&sahne, &kamera, &ayar, agacsiz);
        model.bvh = &bvh;
        const double hizli = sure_olc(&sahne, &kamera, &ayar, agacli);

        int farkli = 0;
        for (int p = 0; p < OLCUM_GENISLIK * OLCUM_YUKSEKLIK; ++p) {
            farkli += agacli[p].x != agacsiz[p].x || agacli[p].y != agacsiz[p].y ||
                      agacli[p].z != agacsiz[p].z;
        }
        printf("%8d %8d %10.0f %12.1f %10.2f %8.1f %14d\n", (int)sayi, (int)bvh.dugum_sayisi,
               1000.0 * kurma, 1000.0 * yavas, 1000.0 * hizli, yavas / hizli, farkli);
        fflush(stdout);
        tamam = farkli == 0;
        if (tamam && i == ADIM - 1) {
            tamam = goruntu_yaz(&sahne, &kamera, izgara);
        }
        bvh_birak(&bvh);
        free(ucgenler);
    }
    return tamam ? EXIT_SUCCESS : EXIT_FAILURE;
}
