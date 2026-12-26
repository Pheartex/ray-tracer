#include "kontrol.h"
#include "renk.h"

static void uc_degerler(Kontrol *k)
{
    KONTROL(k, renk_bayta(0.0) == 0);
    KONTROL(k, renk_bayta(1.0) == 255);
    KONTROL(k, renk_bayta(-0.5) == 0);
    KONTROL(k, renk_bayta(7.0) == 255);
    KONTROL(k, renk_bayta((double)INFINITY) == 255);
    KONTROL(k, renk_bayta((double)NAN) == 0);
    /* Bayta çevirmeden önce de denetleniyor: NaN'ı tamsayıya çevirmek tanımsız ama
     * x86'da çoğunlukla 0 çıkar, yani yukarıdaki kontrol hatayı saklayabilir. */
    KONTROL(k, srgb_kodla((double)NAN) == 0.0);
}

static void bilinen_degerler(Kontrol *k)
{
    /* sRGB eğrisinden elle hesaplandı. Yarı ışık 128 değil 188'dir; 0.001 eğrinin
     * düz kısmında kalır ve 1/2.2 kısayoluyla 3 yerine 11 çıkardı. */
    KONTROL(k, renk_bayta(0.5) == 188);
    KONTROL(k, renk_bayta(0.18) == 118);
    KONTROL(k, renk_bayta(0.05) == 63);
    KONTROL(k, renk_bayta(0.001) == 3);
}

static void egri_bicimi(Kontrol *k)
{
    /* Düz kısım ile üs kısmı kopmadan birleşmeli. */
    KONTROL_YAKIN(k, srgb_kodla(0.0031308), srgb_kodla(0.0031308 + 1e-9), 1e-6);

    int azalan = 0;
    int atlanan = 0;
    int onceki = 0;
    for (int i = 0; i <= 100000; ++i) {
        const int bayt = renk_bayta(i / 100000.0);
        if (bayt < onceki) {
            ++azalan;
        }
        if (bayt > onceki + 1) {
            ++atlanan;
        }
        onceki = bayt;
    }
    KONTROL(k, azalan == 0);
    KONTROL(k, atlanan == 0);
}

int main(void)
{
    Kontrol k = {0};
    uc_degerler(&k);
    bilinen_degerler(&k);
    egri_bicimi(&k);
    return kontrol_bitir(&k, "renk");
}
