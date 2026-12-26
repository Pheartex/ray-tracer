#include "cizim.h"

#include "renk.h"
#include "rng.h"
#include "yol.h"

#include <assert.h>
#include <math.h>
#include <stddef.h>

Vec3 piksel_rengi(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar, int x, int y)
{
    /* Tohum piksel numarası: tek bir üreteç tüm görüntüde paylaşılsaydı her piksel
     * kendinden öncekilere bağlı olur, satırlar ayrı ayrı hesaplanamazdı. */
    Rng rng = rng_kur((uint64_t)y * (uint64_t)ayar->genislik + (uint64_t)x);
    Vec3 toplam = vec3(0.0, 0.0, 0.0);

    /* Piksel kutucuklara bölünüyor ve her birinden rastgele bir nokta alınıyor.
     * Tümüyle rastgele noktalar kümelenip boşluk bırakabilir; tam düzenli ızgara ise
     * damalı zemin gibi düzenli desenlerle çakışıp yeni desenler üretir. */
    for (int j = 0; j < ayar->izgara; ++j) {
        for (int i = 0; i < ayar->izgara; ++i) {
            const double u = (x + (i + rng_birim(&rng)) / ayar->izgara) / ayar->genislik;
            const double v = (y + (j + rng_birim(&rng)) / ayar->izgara) / ayar->yukseklik;
            const Isin isin = kamera_isin(kamera, u, v);
            const Vec3 renk = ayar->yontem == YONTEM_YOL
                                  ? yol_rengi(sahne, isin, ayar->sekme, &rng)
                                  : isin_rengi(sahne, isin, ayar->sekme);
            toplam = vec3_topla(toplam, renk);
        }
    }
    return vec3_olcekle(toplam, exp2(ayar->poz) / ((double)ayar->izgara * ayar->izgara));
}

void satirlari_ciz(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar, int ilk,
                   int son, uint8_t *rgb)
{
    assert(ayar->is_parcacigi >= 1 && ayar->is_parcacigi <= EN_COK_IS_PARCACIGI);

    /* Yarış durumu (data race): iki iş parçacığı aynı veriye aynı anda erişir ve en az biri
     * yazarsa sonuç, hangisinin önce davrandığına bağlı kalır. Burada kilit ya da atomik
     * işlem yok, çünkü paylaşılan hiçbir şeye yazılmıyor:
     *  - sahne, kamera, ayarlar, üçgenler ve ağaç çizim boyunca yalnızca okunuyor;
     *  - her iş parçacığı rgb'nin yalnızca kendi satırına yazıyor, yeri y'den hesaplanıyor.
     *    Ortak ilerleyen tek bir yazma işaretçisi olsaydı yarış tam orada çıkardı;
     *  - rastgele sayı üreteci her pikselde baştan kuruluyor ve piksel_rengi'nin yerelinde.
     * Son madde görüntünün iş parçacığı sayısından bağımsız olmasını da sağlıyor.
     *
     * default(none): paylaşılan her değişken elle yazılmak zorunda; sonradan eklenen bir
     * değişken farkında olmadan paylaşılırsa kod derlenmez.
     *
     * dynamic: gökyüzü satırı ucuz, camdan geçen satır pahalı. Satırlar baştan eşit
     * bölünseydi ucuz payı alan erken bitirip ötekileri beklerdi. */
#pragma omp parallel for default(none) shared(sahne, kamera, ayar, ilk, son, rgb) \
    schedule(dynamic) num_threads(ayar->is_parcacigi)
    for (int y = ilk; y < son; ++y) {
        uint8_t *yaz = rgb + (size_t)y * (size_t)ayar->genislik * 3;
        for (int x = 0; x < ayar->genislik; ++x) {
            const Vec3 renk = piksel_rengi(sahne, kamera, ayar, x, y);
            *yaz++ = renk_bayta(renk.x);
            *yaz++ = renk_bayta(renk.y);
            *yaz++ = renk_bayta(renk.z);
        }
    }
}

void goruntu_ciz(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar, uint8_t *rgb)
{
    satirlari_ciz(sahne, kamera, ayar, 0, ayar->yukseklik, rgb);
}
