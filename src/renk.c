#include "renk.h"

#include <math.h>

double srgb_kodla(double dogrusal)
{
    /* Koşul "dogrusal <= 0" değil "!(dogrusal > 0)": NaN da buraya düşer. NaN'ı
     * tamsayıya çevirmek tanımsız davranıştır. */
    if (!(dogrusal > 0.0)) {
        return 0.0;
    }
    if (dogrusal >= 1.0) {
        return 1.0;
    }
    /* Standardın kendi eğrisi (IEC 61966-2-1). Yaygın 1/2.2 kısayolu orta tonlarda
     * çok yakındır ama sıfırda eğimi sonsuzdur ve koyu tonları bozar; bu yüzden
     * standart, sıfıra yakın kısmı düz bir doğruyla değiştirir. */
    if (dogrusal <= 0.0031308) {
        return 12.92 * dogrusal;
    }
    return 1.055 * pow(dogrusal, 1.0 / 2.4) - 0.055;
}

uint8_t renk_bayta(double dogrusal)
{
    return (uint8_t)(srgb_kodla(dogrusal) * 255.0 + 0.5);
}
