#include "gurultu.h"
#include "kontrol.h"
#include "rng.h"

int main(void)
{
    Kontrol k = {0};
    Rng rng = rng_kur(3);

    double en_az = 1.0;
    double en_cok = 0.0;
    double toplam = 0.0;
    double en_sert = 0.0;
    int aralik_disi = 0;
    enum { ADET = 50000 };
    for (int i = 0; i < ADET; ++i) {
        /* Eksi koordinatlar da var: floor yerine (int) kullanan kod orada kırılır. */
        const double x = 200.0 * rng_birim(&rng) - 100.0;
        const double z = 200.0 * rng_birim(&rng) - 100.0;
        const double g = gurultu(x, z);
        const double kat = kat_gurultu(x, z);
        aralik_disi += !(g >= 0.0 && g <= 1.0) || !(kat >= 0.0 && kat <= 1.0);
        en_az = fmin(en_az, g);
        en_cok = fmax(en_cok, g);
        toplam += g;
        en_sert = fmax(en_sert, fabs(gurultu(x + 1e-4, z) - g) / 1e-4);
        en_sert = fmax(en_sert, fabs(gurultu(x, z + 1e-4) - g) / 1e-4);
    }
    KONTROL(&k, aralik_disi == 0);
    KONTROL(&k, en_az < 0.02 && en_cok > 0.98);
    KONTROL_YAKIN(&k, toplam / ADET, 0.5, 0.01);
    /* Yumuşatmanın en dik yeri 1.5; komşu değerlerin farkı en çok 1. Daha dik bir yer,
     * karelerin sınırında sıçrama demektir. */
    KONTROL(&k, en_sert <= 1.5 + 1e-3);

    /* Tamsayı noktaların iki yanı aynı değere yaklaşır; eksi tarafta ve 0'da da. */
    for (int i = -3; i <= 3; ++i) {
        KONTROL_YAKIN(&k, gurultu(i - 1e-9, 0.4), gurultu(i, 0.4), 1e-8);
        KONTROL_YAKIN(&k, gurultu(0.4, i - 1e-9), gurultu(0.4, i), 1e-8);
    }

    /* Komşu ve simetrik noktalar birbirinin kopyası değil. */
    KONTROL(&k, gurultu(1.0, 2.0) != gurultu(2.0, 1.0));
    KONTROL(&k, gurultu(1.0, 2.0) != gurultu(-1.0, 2.0));
    KONTROL(&k, gurultu(1.0, 2.0) != gurultu(0.0, 3.0));
    KONTROL(&k, kat_gurultu(7.3, -2.1) == kat_gurultu(7.3, -2.1));
    return kontrol_bitir(&k, "gurultu");
}
