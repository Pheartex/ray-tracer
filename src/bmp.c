#include "bmp.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    DOSYA_BASLIGI = 14,
    BILGI_BASLIGI = 40,
    BASLIK_TOPLAM = DOSYA_BASLIGI + BILGI_BASLIGI
};

/* Başlık bir struct olarak tek seferde yazılmıyor: derleyici 2 baytlık imzadan
 * sonra hizalama boşluğu koyar ve dosya bozulur. Bayt bayt yazmak bunu ve
 * işlemcinin bayt sırasına bağımlılığı birlikte ortadan kaldırır. */
static void u16_koy(uint8_t *hedef, uint16_t deger)
{
    hedef[0] = (uint8_t)(deger & 0xFFu);
    hedef[1] = (uint8_t)(deger >> 8);
}

static void u32_koy(uint8_t *hedef, uint32_t deger)
{
    for (int i = 0; i < 4; ++i) {
        hedef[i] = (uint8_t)((deger >> (8 * i)) & 0xFFu);
    }
}

static void baslik_doldur(uint8_t baslik[BASLIK_TOPLAM], int genislik, int yukseklik,
                          uint32_t piksel_bayt)
{
    baslik[0] = 'B';
    baslik[1] = 'M';
    u32_koy(baslik + 2, BASLIK_TOPLAM + piksel_bayt);
    u32_koy(baslik + 10, BASLIK_TOPLAM);

    u32_koy(baslik + 14, BILGI_BASLIGI);
    u32_koy(baslik + 18, (uint32_t)genislik);
    /* Pozitif yükseklik = satırlar alttan üste. Negatifi üstten alta demektir
     * ama her okuyucu desteklemez; yaygın olan biçim seçildi. */
    u32_koy(baslik + 22, (uint32_t)yukseklik);
    u16_koy(baslik + 26, 1);
    u16_koy(baslik + 28, 24);
    u32_koy(baslik + 34, piksel_bayt);
}

static bool satirlari_yaz(FILE *dosya, uint8_t *satir, size_t satir_bayt, int genislik,
                          int yukseklik, const uint8_t *rgb)
{
    const size_t kaynak_adim = (size_t)genislik * 3;

    for (int y = yukseklik - 1; y >= 0; --y) {
        const uint8_t *kaynak = rgb + (size_t)y * kaynak_adim;
        for (size_t i = 0; i < kaynak_adim; i += 3) {
            satir[i + 0] = kaynak[i + 2];
            satir[i + 1] = kaynak[i + 1];
            satir[i + 2] = kaynak[i + 0];
        }
        if (fwrite(satir, 1, satir_bayt, dosya) != satir_bayt) {
            return false;
        }
    }
    return true;
}

BmpSonuc bmp_yaz(const char *yol, int genislik, int yukseklik, const uint8_t *rgb)
{
    if (yol == NULL || rgb == NULL || genislik <= 0 || yukseklik <= 0) {
        return BMP_GECERSIZ_GIRDI;
    }

    /* Hesap 64 bitte: int'te genislik * 3 taşabilir ve bu tanımsız davranıştır.
     * İki tarafın da INT_MAX olduğu en kötü durum bile uint64_t'ye sığar. */
    const uint64_t satir_bayt = ((uint64_t)genislik * 3 + 3) / 4 * 4;
    const uint64_t piksel_bayt = satir_bayt * (uint64_t)yukseklik;

    /* Başlıktaki dosya boyutu alanı 32 bit; daha büyüğü sessizce kırpılırdı. */
    if (piksel_bayt > UINT32_MAX - (uint32_t)BASLIK_TOPLAM) {
        return BMP_GECERSIZ_GIRDI;
    }

    /* calloc: satır sonu dolgusu sıfır kalsın, dosyaya rastgele bellek sızmasın
     * ve aynı görüntü her seferinde aynı baytları üretsin. */
    uint8_t *satir = calloc((size_t)satir_bayt, 1);
    if (satir == NULL) {
        return BMP_BELLEK_YOK;
    }

    /* "b" şart: Windows metin kipinde her 0x0A baytının önüne 0x0D ekler. "c" ise
     * fflush'ın veriyi diske indirmesi için: render'ın ara kaydı bu dosyaya güvenilerek
     * siliniyor. */
    FILE *dosya = fopen(yol, "wbc");
    if (dosya == NULL) {
        free(satir);
        return BMP_DOSYA_HATASI;
    }

    uint8_t baslik[BASLIK_TOPLAM] = {0};
    baslik_doldur(baslik, genislik, yukseklik, (uint32_t)piksel_bayt);

    bool tamam = fwrite(baslik, 1, sizeof baslik, dosya) == sizeof baslik &&
                 satirlari_yaz(dosya, satir, (size_t)satir_bayt, genislik, yukseklik, rgb);

    /* Tamponda bekleyen veri burada yazılır; dolu disk ancak burada görülür. */
    if (fflush(dosya) != 0) {
        tamam = false;
    }
    if (fclose(dosya) != 0) {
        tamam = false;
    }
    free(satir);

    if (!tamam) {
        remove(yol);
        return BMP_DOSYA_HATASI;
    }
    return BMP_TAMAM;
}

const char *bmp_sonuc_metni(BmpSonuc sonuc)
{
    /* default yok: yeni bir hata kodu eklenip burada unutulursa -Wall uyarır. */
    switch (sonuc) {
    case BMP_TAMAM:
        return "tamam";
    case BMP_GECERSIZ_GIRDI:
        return "gecersiz boyut ya da bos isaretci";
    case BMP_BELLEK_YOK:
        return "bellek yetmedi";
    case BMP_DOSYA_HATASI:
        return "dosya yazilamadi";
    }
    return "bilinmeyen hata";
}
