#ifndef BMP_H
#define BMP_H

#include <stdint.h>

typedef enum {
    BMP_TAMAM = 0,
    BMP_GECERSIZ_GIRDI,
    BMP_BELLEK_YOK,
    BMP_DOSYA_HATASI
} BmpSonuc;

/* rgb: üst satırdan başlayan, boşluksuz R,G,B baytları (genislik * yukseklik * 3).
 * BMP'nin ters satır sırası, BGR dizilimi ve dolgusu çağırana sızmasın diye
 * dönüşümün tamamı burada yapılır.
 * Hata olursa diskte yarım dosya bırakılmaz. */
BmpSonuc bmp_yaz(const char *yol, int genislik, int yukseklik, const uint8_t *rgb);

const char *bmp_sonuc_metni(BmpSonuc sonuc);

#endif
