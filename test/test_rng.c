#include "kontrol.h"
#include "rng.h"

static void referans(Kontrol *k)
{
    /* Bilinen SplitMix64 çıktıları: sabitlerden birinde tek bit yanlış olsa üreteç
     * hâlâ rastgele görünür, bunu istatistik testleri yakalayamaz. */
    Rng sifir = rng_kur(0);
    KONTROL(k, rng_u64(&sifir) == 0xE220A8397B1DCDAFu);

    Rng rng = rng_kur(1234567);
    KONTROL(k, rng_u64(&rng) == 6457827717110365317u);
    KONTROL(k, rng_u64(&rng) == 3203168211198807973u);
    KONTROL(k, rng_u64(&rng) == 9817491932198370423u);
}

static void en_buyuk_deger(Kontrol *k)
{
    /* Bu tohum, algoritma tersine çevrilerek bulundu: ilk çıktısı 64 bitin en
     * büyüğü. 1'e yuvarlama hatası yalnızca böyle uç değerlerde ortaya çıkar ve
     * rastgele denemeyle pratikte hiç görülmez. */
    const uint64_t tohum = 0x31628AF67B2131ABu;
    Rng rng = rng_kur(tohum);
    KONTROL(k, rng_u64(&rng) == UINT64_MAX);
    rng = rng_kur(tohum);
    KONTROL(k, rng_birim(&rng) < 1.0);
}

static void birim_aralik(Kontrol *k)
{
    enum { ADET = 100000 };
    Rng rng = rng_kur(42);
    double toplam = 0.0;
    double kare = 0.0;
    int disarida = 0;
    for (int i = 0; i < ADET; ++i) {
        const double x = rng_birim(&rng);
        if (!(x >= 0.0 && x < 1.0)) {
            ++disarida;
        }
        toplam += x;
        kare += x * x;
    }
    KONTROL(k, disarida == 0);
    /* Düzgün dağılım: ortalama 1/2, karelerin ortalaması 1/3. Pay, beklenen
     * istatistik sapmanın yaklaşık beş katı. */
    KONTROL_YAKIN(k, toplam / ADET, 0.5, 0.005);
    KONTROL_YAKIN(k, kare / ADET, 1.0 / 3.0, 0.005);
}

static void komsu_tohumlar(Kontrol *k)
{
    /* Komşu pikseller ardışık tohum alıyor. İlk değerleri birbirine bağlı olsaydı
     * görüntüde çizgiler oluşurdu; bağıntı katsayısı sıfıra yakın olmalı. */
    enum { ADET = 100000 };
    double toplam = 0.0;
    for (uint64_t i = 0; i < ADET; ++i) {
        Rng a = rng_kur(i);
        Rng b = rng_kur(i + 1);
        toplam += (rng_birim(&a) - 0.5) * (rng_birim(&b) - 0.5);
    }
    KONTROL_YAKIN(k, toplam / ADET * 12.0, 0.0, 0.02);
}

int main(void)
{
    Kontrol k = {0};
    referans(&k);
    en_buyuk_deger(&k);
    birim_aralik(&k);
    komsu_tohumlar(&k);
    return kontrol_bitir(&k, "rng");
}
