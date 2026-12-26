#ifndef CIZIM_H
#define CIZIM_H

#include "kamera.h"
#include "sahne.h"
#include "vec3.h"

#include <stdint.h>

/* HIZLI: gürültüsüz, dolaylı ışık yerine sabit ortam payı (Whitted, 1980).
 * YOL: path tracing; dolaylı ışığı hesaplar, az örnekte gürültülüdür. */
typedef enum {
    YONTEM_HIZLI = 0,
    YONTEM_YOL
} Yontem;

/* Bütün çekirdekleri kullanmak dizüstünü ısıtıp kapatabiliyor; sınır bu yüzden var.
 * Tek yerde duruyor ki ortam değişkeni ya da yanlış bir çağrı onu aşamasın. */
enum { EN_COK_IS_PARCACIGI = 4 };

/* Piksel başına izgara * izgara örnek alınır. sekme, bir ışının en çok kaç kez
 * yansıyacağıdır ve 0 olabilir; genislik, yukseklik ve izgara en az 1 olmalı. */
typedef struct {
    int genislik;
    int yukseklik;
    int izgara;
    int sekme;
    Yontem yontem;
    /* Fotoğraftaki gibi durak cinsinden: +1 iki kat, -1 yarı ışık, 0 değişiklik yok. */
    double poz;
    /* Satırların aynı anda kaç iş parçacığıyla çizileceği: 1 ile
     * EN_COK_IS_PARCACIGI arası. Görüntüyü değil yalnızca süreyi değiştirir. */
    int is_parcacigi;
} CizimAyari;

/* Bir pikselin doğrusal (gamasız) rengi. Yalnızca parametrelerine bağlı: pikseller
 * hangi sırayla ya da hangi iş parçacığında hesaplanırsa hesaplansın sonuç aynı. */
Vec3 piksel_rengi(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar, int x, int y);

/* rgb: genislik * yukseklik * 3 bayt, üst satırdan başlar. satirlari_ciz yalnızca
 * [ilk, son) satırlarını yazar; rgb yine görüntünün başını gösterir. */
void satirlari_ciz(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar, int ilk,
                   int son, uint8_t *rgb);
void goruntu_ciz(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar, uint8_t *rgb);

#endif
