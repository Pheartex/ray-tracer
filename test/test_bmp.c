#include "bmp.h"
#include "kontrol.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define GECICI_YOL "build/test_bmp_gecici.bmp"

static uint32_t u32_oku(const uint8_t *b)
{
    return (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
}

/* Her piksel ve kanal ayırt edilebilir olmalı ki kayma ya da R-B takası gizlenmesin. */
static uint8_t beklenen_kanal(int x, int y, int kanal)
{
    return (uint8_t)((x * 7 + y * 31 + kanal * 101 + 1) % 256);
}

static uint8_t *desen_olustur(int genislik, int yukseklik)
{
    uint8_t *rgb = malloc((size_t)genislik * (size_t)yukseklik * 3);
    if (rgb == NULL) {
        return NULL;
    }
    uint8_t *yaz = rgb;
    for (int y = 0; y < yukseklik; ++y) {
        for (int x = 0; x < genislik; ++x) {
            for (int kanal = 0; kanal < 3; ++kanal) {
                *yaz++ = beklenen_kanal(x, y, kanal);
            }
        }
    }
    return rgb;
}

static uint8_t *dosya_oku(const char *yol, size_t *boyut)
{
    *boyut = 0;
    FILE *dosya = fopen(yol, "rb");
    if (dosya == NULL) {
        return NULL;
    }
    uint8_t *veri = NULL;
    if (fseek(dosya, 0, SEEK_END) == 0) {
        const long uzunluk = ftell(dosya);
        if (uzunluk > 0 && fseek(dosya, 0, SEEK_SET) == 0) {
            veri = malloc((size_t)uzunluk);
            if (veri != NULL) {
                *boyut = fread(veri, 1, (size_t)uzunluk, dosya);
            }
        }
    }
    fclose(dosya);
    return veri;
}

/* satir_bayt elle verilir: testte aynı formülü kullanmak formüldeki hatayı gizlerdi. */
static void boyut_testi(Kontrol *k, int genislik, int yukseklik, size_t satir_bayt)
{
    uint8_t *rgb = desen_olustur(genislik, yukseklik);
    KONTROL(k, rgb != NULL);
    if (rgb == NULL) {
        return;
    }
    KONTROL(k, bmp_yaz(GECICI_YOL, genislik, yukseklik, rgb) == BMP_TAMAM);
    free(rgb);

    size_t boyut = 0;
    uint8_t *veri = dosya_oku(GECICI_YOL, &boyut);
    const size_t beklenen_boyut = 54 + satir_bayt * (size_t)yukseklik;
    KONTROL(k, veri != NULL);
    KONTROL(k, boyut == beklenen_boyut);
    if (veri == NULL || boyut != beklenen_boyut) {
        printf("  (genislik %d)\n", genislik);
        free(veri);
        remove(GECICI_YOL);
        return;
    }

    KONTROL(k, veri[0] == 'B' && veri[1] == 'M');
    KONTROL(k, u32_oku(veri + 2) == boyut);
    KONTROL(k, u32_oku(veri + 10) == 54);
    KONTROL(k, u32_oku(veri + 14) == 40);
    KONTROL(k, u32_oku(veri + 18) == (uint32_t)genislik);
    KONTROL(k, u32_oku(veri + 22) == (uint32_t)yukseklik);
    KONTROL(k, veri[26] == 1 && veri[27] == 0);
    KONTROL(k, veri[28] == 24 && veri[29] == 0);
    KONTROL(k, u32_oku(veri + 30) == 0);

    int yanlis_piksel = 0;
    int kirli_dolgu = 0;
    for (int y = 0; y < yukseklik; ++y) {
        const uint8_t *satir = veri + 54 + (size_t)(yukseklik - 1 - y) * satir_bayt;
        for (int x = 0; x < genislik; ++x) {
            const uint8_t *bgr = satir + (size_t)x * 3;
            if (bgr[0] != beklenen_kanal(x, y, 2) || bgr[1] != beklenen_kanal(x, y, 1) ||
                bgr[2] != beklenen_kanal(x, y, 0)) {
                ++yanlis_piksel;
            }
        }
        for (size_t i = (size_t)genislik * 3; i < satir_bayt; ++i) {
            if (satir[i] != 0) {
                ++kirli_dolgu;
            }
        }
    }
    KONTROL(k, yanlis_piksel == 0);
    KONTROL(k, kirli_dolgu == 0);

    free(veri);
    remove(GECICI_YOL);
}

static void gecersiz_girdi_testi(Kontrol *k)
{
    const uint8_t piksel[3] = {1, 2, 3};

    KONTROL(k, bmp_yaz(GECICI_YOL, 0, 1, piksel) == BMP_GECERSIZ_GIRDI);
    KONTROL(k, bmp_yaz(GECICI_YOL, 1, -1, piksel) == BMP_GECERSIZ_GIRDI);
    KONTROL(k, bmp_yaz(GECICI_YOL, 1, 1, NULL) == BMP_GECERSIZ_GIRDI);
    KONTROL(k, bmp_yaz(NULL, 1, 1, piksel) == BMP_GECERSIZ_GIRDI);

    /* 32 bitlik boyut alanını aşan istek, piksellere dokunulmadan reddedilmeli. */
    KONTROL(k, bmp_yaz(GECICI_YOL, INT_MAX, INT_MAX, piksel) == BMP_GECERSIZ_GIRDI);
    KONTROL(k, bmp_yaz(GECICI_YOL, 40000, 40000, piksel) == BMP_GECERSIZ_GIRDI);

    KONTROL(k, bmp_yaz("build/olmayan_klasor/a.bmp", 1, 1, piksel) == BMP_DOSYA_HATASI);

    KONTROL(k, strcmp(bmp_sonuc_metni(BMP_TAMAM), "tamam") == 0);
}

int main(void)
{
    Kontrol k = {0};

    /* Genişliğin 4'e bölümünden kalan dört durum da denenmeli; dolgu her birinde
     * farklıdır (sırasıyla 1, 2, 3, 0 bayt) ve yalnızca 320 denense hata gizlenir. */
    boyut_testi(&k, 1, 3, 4);
    boyut_testi(&k, 2, 3, 8);
    boyut_testi(&k, 3, 3, 12);
    boyut_testi(&k, 4, 3, 12);
    boyut_testi(&k, 5, 1, 16);

    boyut_testi(&k, 320, 4, 960);
    boyut_testi(&k, 321, 4, 964);
    boyut_testi(&k, 322, 4, 968);
    boyut_testi(&k, 323, 4, 972);

    gecersiz_girdi_testi(&k);

    return kontrol_bitir(&k, "bmp");
}
