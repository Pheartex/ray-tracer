#include "gurultu.h"

#include "rng.h"

#include <math.h>

static double kose_degeri(int64_t i, int64_t j)
{
    /* İki koordinat tek tohuma iki büyük tek sayıyla katılıyor. Düz i + j olsaydı aynı
     * köşegendeki bütün noktalar aynı değeri alırdı. */
    Rng rng = rng_kur((uint64_t)i * 0x9E3779B185EBCA87u ^ (uint64_t)j * 0xC2B2AE3D27D4EB4Fu);
    return rng_birim(&rng);
}

/* Eğimi iki uçta da 0: doğrusal geçişte karelerin kenarları kırık çizgi olarak görünürdü. */
static double yumusat(double t)
{
    return t * t * (3.0 - 2.0 * t);
}

static double karistir(double a, double b, double t)
{
    return a * (1.0 - t) + b * t;
}

double gurultu(double x, double z)
{
    const double taban_x = floor(x);
    const double taban_z = floor(z);
    const int64_t i = (int64_t)taban_x;
    const int64_t j = (int64_t)taban_z;
    const double u = yumusat(x - taban_x);
    const double v = yumusat(z - taban_z);
    return karistir(karistir(kose_degeri(i, j), kose_degeri(i + 1, j), u),
                    karistir(kose_degeri(i, j + 1), kose_degeri(i + 1, j + 1), u), v);
}

double kat_gurultu(double x, double z)
{
    double toplam = 0.0;
    double pay = 0.5;
    for (int i = 0; i < 5; ++i) {
        toplam += pay * gurultu(x, z);
        /* Tam 2 yerine 2.03 ve kaydırma: katların tamsayı noktaları üst üste gelirse
         * yumuşatmanın düz kaldığı yerler birikir ve kare kare iz bırakır. */
        x = 2.03 * x + 5.0;
        z = 2.03 * z + 9.0;
        pay *= 0.5;
    }
    return toplam;
}
