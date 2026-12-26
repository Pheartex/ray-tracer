#include "kontrol.h"
#include "render.h"

#include <stdint.h>
#include <string.h>

/* Satır sayısı bir parçadan (32) uzun ve ona bölünmüyor. */
enum { GENISLIK = 20, YUKSEKLIK = 75, SATIR_BAYT = GENISLIK * 3 };
/* Kayıt dosyasının biçimi: başlık, sonra satır ve özeti. */
enum { BASLIK_BAYT = 16, KAYIT_BAYT = SATIR_BAYT + 8, EN_COK_BAYT = 16384 };

static const char *const YOL = "build/test_render.bmp";
static const char *const YARIM = "build/test_render.bmp.yarim";

typedef struct {
    uint8_t veri[EN_COK_BAYT];
    size_t boyut;
} Dosya;

static bool dosya_oku(const char *yol, Dosya *d)
{
    d->boyut = 0;
    FILE *f = fopen(yol, "rb");
    if (f == NULL) {
        return false;
    }
    d->boyut = fread(d->veri, 1, sizeof d->veri, f);
    fclose(f);
    return true;
}

static void dosya_yaz(Kontrol *k, const char *yol, const Dosya *d)
{
    FILE *f = fopen(yol, "wb");
    KONTROL(k, f != NULL);
    if (f != NULL) {
        KONTROL(k, fwrite(d->veri, 1, d->boyut, f) == d->boyut);
        fclose(f);
    }
}

static bool ayni_dosya(const Dosya *a, const Dosya *b)
{
    return a->boyut == b->boyut && memcmp(a->veri, b->veri, a->boyut) == 0;
}

typedef struct {
    Sahne sahne;
    Kamera kamera;
    CizimAyari ayar;
    /* Kesintisiz çizilmiş görüntünün BMP'si. */
    Dosya dogru;
} Duzenek;

static RenderKod ciz(const Duzenek *d, int sinir, int *hazir)
{
    return render_al(&d->sahne, &d->kamera, &d->ayar, YOL, sinir, hazir);
}

/* Kaldığı yerden bitirir; sonuç kesintisiz çizilenle aynı ve ara kayıt silinmiş olmalı. */
static void bitir_ve_karsilastir(Kontrol *k, const Duzenek *d)
{
    int hazir;
    Dosya sonuc;
    KONTROL(k, ciz(d, 0, &hazir) == RENDER_BITTI);
    KONTROL(k, hazir == YUKSEKLIK);
    KONTROL(k, dosya_oku(YOL, &sonuc) && ayni_dosya(&sonuc, &d->dogru));
    KONTROL(k, !dosya_oku(YARIM, &sonuc));
    remove(YOL);
}

static void parca_parca(Kontrol *k, const Duzenek *duzenek)
{
    const int sinirlar[] = {1, 7, 31, 32, 33, YUKSEKLIK - 1, YUKSEKLIK, YUKSEKLIK + 1};
    for (int i = 0; i < 8; ++i) {
        Duzenek d = *duzenek;
        int biten = 0;
        int adim = 0;
        RenderKod kod = RENDER_YARIM;
        while (kod == RENDER_YARIM && adim < 100) {
            /* Her parça başka sayıda iş parçacığıyla: kayıt buna bağlı olmamalı. */
            d.ayar.is_parcacigi = 1 + adim % EN_COK_IS_PARCACIGI;
            int hazir;
            kod = ciz(&d, sinirlar[i], &hazir);
            KONTROL(k, hazir == (biten + sinirlar[i] < YUKSEKLIK ? biten + sinirlar[i]
                                                                 : YUKSEKLIK));
            biten = hazir;
            ++adim;
        }
        KONTROL(k, kod == RENDER_BITTI);
        KONTROL(k, adim == (YUKSEKLIK + sinirlar[i] - 1) / sinirlar[i]);
        Dosya sonuc;
        KONTROL(k, dosya_oku(YOL, &sonuc) && ayni_dosya(&sonuc, &d.dogru));
        KONTROL(k, !dosya_oku(YARIM, &sonuc));
        remove(YOL);
    }
}

/* Bozuk kaydı yerine koyar, bir satır çizdirerek kaç satırın kurtarıldığına bakar.
 * sonraki: o satır yerine konduktan sonra baştan sona sağlam olan satır sayısı. */
static void kurtarilan(Kontrol *k, const Duzenek *d, const Dosya *bozuk, int beklenen,
                       int sonraki)
{
    dosya_yaz(k, YARIM, bozuk);
    int hazir;
    KONTROL(k, ciz(d, 1, &hazir) == RENDER_YARIM);
    KONTROL(k, hazir == beklenen + 1);
    /* Yeni satır bozuk olanın yerine yazılmış olmalı; dosyanın sonuna eklenseydi her
     * çalışma aynı bozuk satıra takılır, render hiç ilerlemezdi. Bozuk satırın arkasında
     * sağlam satırlar kalmışsa onlar da yeniden işe yarar. */
    KONTROL(k, ciz(d, 1, &hazir) == RENDER_YARIM);
    KONTROL(k, hazir == sonraki + 1);
    bitir_ve_karsilastir(k, d);
}

static void bozuk_kayitlar(Kontrol *k, const Duzenek *d)
{
    enum { DOLU = 40 };
    int hazir;
    Dosya saglam;
    KONTROL(k, ciz(d, DOLU, &hazir) == RENDER_YARIM);
    KONTROL(k, dosya_oku(YARIM, &saglam));
    KONTROL(k, saglam.boyut == BASLIK_BAYT + DOLU * KAYIT_BAYT);
    kurtarilan(k, d, &saglam, DOLU, DOLU + 1);

    /* Satırın, özetin ve başlığın ortasında kesilmiş; hiç yazılmamış. */
    const struct {
        size_t boyut;
        int beklenen;
    } kesik[] = {
        {BASLIK_BAYT + 12 * KAYIT_BAYT + 30, 12},
        {BASLIK_BAYT + 12 * KAYIT_BAYT + SATIR_BAYT + 3, 12},
        {BASLIK_BAYT + 12 * KAYIT_BAYT, 12},
        {BASLIK_BAYT, 0},
        {9, 0},
        {0, 0},
    };
    for (int i = 0; i < 6; ++i) {
        Dosya bozuk = saglam;
        bozuk.boyut = kesik[i].boyut;
        kurtarilan(k, d, &bozuk, kesik[i].beklenen, kesik[i].beklenen + 1);
    }

    /* Ani kapanmada dosyanın boyu doğru ama içi sıfır kalabilir. */
    Dosya bozuk = saglam;
    memset(bozuk.veri + BASLIK_BAYT + 20 * KAYIT_BAYT, 0, 20 * KAYIT_BAYT);
    kurtarilan(k, d, &bozuk, 20, 21);
    memset(bozuk.veri, 0, bozuk.boyut);
    kurtarilan(k, d, &bozuk, 0, 1);

    /* Tek bitlik bozulma: satırda ve özetinde. */
    bozuk = saglam;
    bozuk.veri[BASLIK_BAYT + 5 * KAYIT_BAYT + 17] ^= 0x10u;
    kurtarilan(k, d, &bozuk, 5, DOLU);
    bozuk = saglam;
    bozuk.veri[BASLIK_BAYT + 5 * KAYIT_BAYT + SATIR_BAYT] ^= 0x01u;
    kurtarilan(k, d, &bozuk, 5, DOLU);

    /* İçeriği sağlam ama yeri yanlış iki satır. */
    bozuk = saglam;
    memcpy(bozuk.veri + BASLIK_BAYT + 8 * KAYIT_BAYT, saglam.veri + BASLIK_BAYT + 9 * KAYIT_BAYT,
           KAYIT_BAYT);
    kurtarilan(k, d, &bozuk, 8, DOLU);
}

/* Başka bir görüntünün kaydı ne karıştırılmalı ne de ezilmeli. */
static void baska_goruntu(Kontrol *k, const Duzenek *duzenek)
{
    int hazir;
    Dosya once;
    Dosya sonra;
    KONTROL(k, ciz(duzenek, 10, &hazir) == RENDER_YARIM);
    KONTROL(k, dosya_oku(YARIM, &once));

    SahneKuresi kure = duzenek->sahne.kureler[0];
    kure.malzeme.renk.x += 0.1;
    Duzenek farkli[7];
    for (int i = 0; i < 7; ++i) {
        farkli[i] = *duzenek;
    }
    farkli[0].ayar.izgara += 1;
    farkli[1].ayar.sekme += 1;
    farkli[2].ayar.poz += 1e-9;
    farkli[3].ayar.yontem = YONTEM_HIZLI;
    farkli[4].ayar.yukseklik += 1;
    farkli[5].sahne.kureler = &kure;
    farkli[6].sahne.gunes_gucu += 0.1;
    for (int i = 0; i < 7; ++i) {
        KONTROL(k, ciz(&farkli[i], 0, &hazir) == RENDER_BASKA_GORUNTU);
        KONTROL(k, hazir == 0);
        KONTROL(k, dosya_oku(YARIM, &sonra) && ayni_dosya(&once, &sonra));
        KONTROL(k, !dosya_oku(YOL, &sonra));
    }
    bitir_ve_karsilastir(k, duzenek);

    /* Bizim olmayan bir dosya. */
    Dosya yabanci = {.boyut = 64};
    memset(yabanci.veri, 'x', yabanci.boyut);
    dosya_yaz(k, YARIM, &yabanci);
    KONTROL(k, ciz(duzenek, 0, &hazir) == RENDER_BASKA_GORUNTU);
    KONTROL(k, dosya_oku(YARIM, &sonra) && ayni_dosya(&yabanci, &sonra));
    remove(YARIM);
}

static void yazma_hatalari(Kontrol *k, const Duzenek *d)
{
    int hazir;
    KONTROL(k, render_al(&d->sahne, &d->kamera, &d->ayar, "build/yok/x.bmp", 0, &hazir) ==
                   RENDER_KAYIT_HATASI);

    /* Çıktı adı bir klasör: satırlar çizilir ama BMP açılamaz. Emek kaybolmamalı. */
    static const char *const KLASOR = "build";
    static const char *const KLASOR_YARIM = "build.yarim";
    Dosya kayit;
    KONTROL(k, render_al(&d->sahne, &d->kamera, &d->ayar, KLASOR, 0, &hazir) ==
                   RENDER_BMP_HATASI);
    KONTROL(k, dosya_oku(KLASOR_YARIM, &kayit));
    KONTROL(k, kayit.boyut == BASLIK_BAYT + YUKSEKLIK * KAYIT_BAYT);
    remove(KLASOR_YARIM);
}

int main(void)
{
    Kontrol k = {0};
    const SahneKuresi kureler[] = {
        {{vec3(0.0, 0.0, -4.0), 1.0}, malzeme_parlak(vec3(0.7, 0.2, 0.1), 0.3)},
        {{vec3(0.6, 0.9, -3.5), 0.5}, malzeme_cam(1.5)},
    };
    static Duzenek d;
    d.sahne = (Sahne){.kureler = kureler,
                      .kure_sayisi = 2,
                      .gunes_yonu = vec3(0.0, 0.6, 0.8),
                      .gunes_gucu = 0.8,
                      .ortam = 0.2};
    d.ayar = (CizimAyari){.genislik = GENISLIK, .yukseklik = YUKSEKLIK, .izgara = 2, .sekme = 4,
                          .yontem = YONTEM_YOL, .poz = -0.5, .is_parcacigi = 2};
    KONTROL(&k, kamera_kur(&d.kamera, vec3(0.0, 0.0, 0.0), vec3(0.0, 0.0, -1.0),
                           vec3(0.0, 1.0, 0.0), 60.0, (double)GENISLIK / YUKSEKLIK));

    static uint8_t rgb[YUKSEKLIK * SATIR_BAYT];
    goruntu_ciz(&d.sahne, &d.kamera, &d.ayar, rgb);
    KONTROL(&k, bmp_yaz(YOL, GENISLIK, YUKSEKLIK, rgb) == BMP_TAMAM);
    KONTROL(&k, dosya_oku(YOL, &d.dogru));
    remove(YOL);
    /* Yarıda kalmış eski bir test koşusunun artığı sonucu bozmasın. */
    remove(YARIM);

    bitir_ve_karsilastir(&k, &d);
    parca_parca(&k, &d);
    bozuk_kayitlar(&k, &d);
    baska_goruntu(&k, &d);
    yazma_hatalari(&k, &d);
    return kontrol_bitir(&k, "render");
}
