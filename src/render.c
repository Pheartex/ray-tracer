#include "render.h"

#include "kayit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Bu kadar satırda bir kaydediliyor. Az olsaydı iş parçacıkları her parçanın sonunda
 * birbirini daha sık beklerdi, çok olsaydı kapanmada daha çok iş kaybolurdu. */
enum { PARCA_SATIRI = 32 };

enum { TASLAK_GENISLIK = 160, TASLAK_YUKSEKLIK = 90 };

/* Görüntüyü belirleyen her şeyin özeti. Sahnenin alanlarını tek tek saymak yerine küçük
 * bir taslak çiziliyor: üçgen, renk, ışık, kamera ya da kod değişirse taslak da değişir
 * ve yeni eklenen bir alanı buraya yazmayı unutmak diye bir hata olmaz. İş parçacığı
 * sayısı bilerek yok: sonucu değiştirmiyor, arada değiştirilebilir. */
static uint64_t goruntu_kimligi(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar,
                                uint8_t *taslak, size_t taslak_bayt)
{
    CizimAyari kucuk = *ayar;
    kucuk.genislik = TASLAK_GENISLIK;
    kucuk.yukseklik = TASLAK_YUKSEKLIK;
    kucuk.izgara = 1;
    goruntu_ciz(sahne, kamera, &kucuk, taslak);

    const int sayilar[] = {ayar->genislik, ayar->yukseklik, ayar->izgara, ayar->sekme,
                           (int)ayar->yontem};
    uint64_t kimlik = ozet(sayilar, sizeof sayilar, OZET_BASLANGICI);
    kimlik = ozet(&ayar->poz, sizeof ayar->poz, kimlik);
    return ozet(taslak, taslak_bayt, kimlik);
}

static RenderKod satirlari_tamamla(const Sahne *sahne, const Kamera *kamera,
                                   const CizimAyari *ayar, const char *yarim_yol, uint8_t *rgb,
                                   uint64_t kimlik, int satir_siniri, int *hazir)
{
    Kayit kayit;
    const KayitKod kod = kayit_ac(&kayit, yarim_yol, kimlik, (size_t)ayar->genislik * 3,
                                  ayar->yukseklik, rgb, hazir);
    if (kod != KAYIT_TAMAM) {
        return kod == KAYIT_BASKA_GORUNTU ? RENDER_BASKA_GORUNTU : RENDER_KAYIT_HATASI;
    }

    int hedef = ayar->yukseklik;
    if (satir_siniri > 0 && hedef - *hazir > satir_siniri) {
        hedef = *hazir + satir_siniri;
    }
    while (*hazir < hedef) {
        const int son = hedef - *hazir > PARCA_SATIRI ? *hazir + PARCA_SATIRI : hedef;
        satirlari_ciz(sahne, kamera, ayar, *hazir, son, rgb);
        /* Kayıtsız sürdürmek yerine duruyor: disk dolduysa saatler sonra BMP de
         * yazılamazdı. */
        if (!kayit_ekle(&kayit, rgb, *hazir, son)) {
            kayit_kapat(&kayit);
            return RENDER_KAYIT_HATASI;
        }
        *hazir = son;
    }
    kayit_kapat(&kayit);
    return *hazir == ayar->yukseklik ? RENDER_BITTI : RENDER_YARIM;
}

RenderKod render_al(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar,
                    const char *yol, int satir_siniri, int *hazir)
{
    static const char UZANTI[] = ".yarim";
    const size_t taslak_bayt = (size_t)TASLAK_GENISLIK * TASLAK_YUKSEKLIK * 3;
    const size_t rgb_bayt = (size_t)ayar->genislik * (size_t)ayar->yukseklik * 3;

    *hazir = 0;
    char *yarim_yol = malloc(strlen(yol) + sizeof UZANTI);
    /* Taslak ile görüntü aynı anda gerekmiyor; tek tampon ikisine de yetiyor. */
    uint8_t *rgb = malloc(rgb_bayt > taslak_bayt ? rgb_bayt : taslak_bayt);
    if (yarim_yol == NULL || rgb == NULL) {
        free(yarim_yol);
        free(rgb);
        return RENDER_BELLEK_YOK;
    }
    strcpy(yarim_yol, yol);
    strcat(yarim_yol, UZANTI);

    const uint64_t kimlik = goruntu_kimligi(sahne, kamera, ayar, rgb, taslak_bayt);
    RenderKod sonuc =
        satirlari_tamamla(sahne, kamera, ayar, yarim_yol, rgb, kimlik, satir_siniri, hazir);
    if (sonuc == RENDER_BITTI) {
        /* Ara kayıt ancak görüntü diske indikten sonra siliniyor. */
        if (bmp_yaz(yol, ayar->genislik, ayar->yukseklik, rgb) == BMP_TAMAM) {
            remove(yarim_yol);
        } else {
            sonuc = RENDER_BMP_HATASI;
        }
    }
    free(yarim_yol);
    free(rgb);
    return sonuc;
}

const char *render_kod_metni(RenderKod kod)
{
    switch (kod) {
    case RENDER_BITTI:
        return "bitti";
    case RENDER_YARIM:
        return "yarim, ayni komutla surer";
    case RENDER_BELLEK_YOK:
        return "bellek yetmedi";
    case RENDER_BASKA_GORUNTU:
        return "yaninda baska ayar ya da sahneden kalma .yarim dosyasi var; "
               "baska bir cikti adi verin ya da o dosyayi silin";
    case RENDER_KAYIT_HATASI:
        return ".yarim dosyasi okunamadi ya da yazilamadi";
    case RENDER_BMP_HATASI:
        return "BMP yazilamadi; satirlar .yarim dosyasinda, ayni komut yeniden dener";
    }
    return "bilinmeyen hata";
}
