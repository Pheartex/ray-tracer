#ifndef KONTROL_H
#define KONTROL_H

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* Testlerde assert yerine bu kullanılıyor: assert ilk hatada programı bitirir,
 * oysa hangi kontrollerin birlikte düştüğü hatanın yerini bulmaya yarar.
 * Sayaç global değil, çağıranın elinde. */
typedef struct {
    int toplam;
    int hatali;
} Kontrol;

static inline void kontrol_et(Kontrol *k, bool kosul, const char *ifade, const char *dosya,
                              int satir)
{
    ++k->toplam;
    if (!kosul) {
        ++k->hatali;
        printf("  %s:%d  %s\n", dosya, satir, ifade);
    }
}

static inline int kontrol_bitir(const Kontrol *k, const char *ad)
{
    printf("%-10s %d/%d kontrol gecti\n", ad, k->toplam - k->hatali, k->toplam);
    return k->hatali == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

#define KONTROL(k, kosul) kontrol_et((k), (kosul), #kosul, __FILE__, __LINE__)

/* fabs(...) <= tolerans NaN için yanlıştır; NaN üreten kod testten geçemez. */
#define KONTROL_YAKIN(k, a, b, tolerans) \
    kontrol_et((k), fabs((a) - (b)) <= (tolerans), #a " ~ " #b, __FILE__, __LINE__)

#endif
