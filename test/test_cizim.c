#include "cizim.h"
#include "kontrol.h"
#include "renk.h"

#include <string.h>

#define TOLERANS 1e-12

static const Vec3 ACIK = {0.8, 0.8, 0.8};
static const Vec3 KOYU = {0.1, 0.2, 0.3};

static bool yakin(Vec3 a, Vec3 b)
{
    return vec3_uzunluk(vec3_cikar(a, b)) <= TOLERANS;
}

/* Dev kareler: görüntüye tek bir renk sınırı girer. x = 0 sınırının pozitif yanı
 * (z > 0 iken) ve z = 0 sınırının pozitif yanı (x > 0 iken) açık renktir.
 * Sahnelerde ortam = 1, yani aydınlanma devre dışı. */
static SahneDuzlemi iki_renkli_zemin(void)
{
    return (SahneDuzlemi){
        .duzlem = {vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)},
        .malzeme_a = malzeme_mat(ACIK),
        .malzeme_b = malzeme_mat(KOYU),
        .kare_boyu = 10000.0,
    };
}

/* Zemine dik bakar; bir piksel zeminde 1 birimlik karedir. Görüntüde sağ +x, aşağı
 * +z yönüdür. */
static Kamera tepeden_bakan(Kontrol *k, const CizimAyari *ayar, double merkez_x, double merkez_z)
{
    const double yukseklik = 10.0;
    const double fov = 2.0 * atan(ayar->yukseklik / 2.0 / yukseklik) * 180.0 / PI;
    Kamera kamera = {0};
    KONTROL(k, kamera_kur(&kamera, vec3(merkez_x, yukseklik, merkez_z),
                          vec3(merkez_x, 0.0, merkez_z), vec3(0.0, 0.0, -1.0), fov,
                          (double)ayar->genislik / ayar->yukseklik));
    return kamera;
}

static void ortalama(Kontrol *k)
{
    const SahneDuzlemi zemin = iki_renkli_zemin();
    const Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1, .ortam = 1.0};

    /* Sınır tek pikselin tam ortasında. Çift ızgarada kutucukların yarısı her iki
     * yanda kalır; sonuç şansa değil yalnızca bölünmeye bağlı ve tam ortadır. */
    const int izgaralar[] = {2, 4, 8};
    for (int i = 0; i < 6; ++i) {
        const CizimAyari ayar = {
            .genislik = 1, .yukseklik = 1, .izgara = izgaralar[i / 2], .is_parcacigi = 1};
        /* Sınır bir dikey, bir yatay: bölünme iki eksende de sınanıyor. */
        const Kamera kamera = i % 2 == 0 ? tepeden_bakan(k, &ayar, 0.0, 500.0)
                                         : tepeden_bakan(k, &ayar, 500.0, 0.0);
        KONTROL(k, yakin(piksel_rengi(&sahne, &kamera, &ayar, 0, 0),
                         vec3_karistir(KOYU, ACIK, 0.5)));

        /* Ortalama doğrusal değerlerde alınmalı: önce kodlayıp sonra ortalamak
         * kırmızı kanalda 179 değil 160 verirdi. */
        uint8_t rgb[3] = {0};
        goruntu_ciz(&sahne, &kamera, &ayar, rgb);
        KONTROL(k, rgb[0] == renk_bayta(0.45));
        KONTROL(k, rgb[1] == renk_bayta(0.50));
        KONTROL(k, rgb[2] == renk_bayta(0.55));
    }

    /* Dört karenin birleştiği köşe pikselin ortasında: çapraz kareler aynı renk.
     * Örnekler iki eksende birden dağılmayıp köşegene dizilseydi yalnızca açık
     * kareleri görürdü; yukarıdaki tek sınırlı durumlar bunu fark edemez. */
    for (int i = 0; i < 3; ++i) {
        const CizimAyari ayar = {.genislik = 1, .yukseklik = 1, .izgara = izgaralar[i], .sekme = 0};
        const Kamera kamera = tepeden_bakan(k, &ayar, 0.0, 0.0);
        KONTROL(k, yakin(piksel_rengi(&sahne, &kamera, &ayar, 0, 0),
                         vec3_karistir(KOYU, ACIK, 0.5)));
    }

    /* Sınırdan uzak piksel ızgara boyundan bağımsız olarak düz renk kalır. */
    for (int izgara = 1; izgara <= 5; ++izgara) {
        const CizimAyari ayar = {.genislik = 1, .yukseklik = 1, .izgara = izgara, .sekme = 0};
        const Kamera kamera = tepeden_bakan(k, &ayar, 500.0, 500.0);
        KONTROL(k, yakin(piksel_rengi(&sahne, &kamera, &ayar, 0, 0), ACIK));
    }
}

static void titretme(Kontrol *k)
{
    /* Tek sütun ve tek satır: sınır her pikselin %30'unda, piksel başına tek örnek.
     * Hep piksel ortasına bakan ya da bütün piksellerde aynı deseni kullanan kod
     * hepsini aynı renkte görürdü; doğru kodda yaklaşık %70'i açık olmalı. */
    enum { ADET = 1000 };
    const SahneDuzlemi zemin = iki_renkli_zemin();
    const Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1, .ortam = 1.0};
    const CizimAyari ayarlar[] = {
        {.genislik = 1, .yukseklik = ADET, .izgara = 1},
        {.genislik = ADET, .yukseklik = 1, .izgara = 1},
    };
    const Kamera kameralar[] = {tepeden_bakan(k, &ayarlar[0], 0.2, 5000.0),
                                tepeden_bakan(k, &ayarlar[1], 5000.0, 0.2)};
    for (int yon = 0; yon < 2; ++yon) {
        int acik = 0;
        int koyu = 0;
        for (int i = 0; i < ADET; ++i) {
            const Vec3 renk = piksel_rengi(&sahne, &kameralar[yon], &ayarlar[yon],
                                           yon == 0 ? 0 : i, yon == 0 ? i : 0);
            acik += yakin(renk, ACIK);
            koyu += yakin(renk, KOYU);
        }
        KONTROL(k, acik + koyu == ADET);
        KONTROL_YAKIN(k, acik / (double)ADET, 0.7, 0.05);
    }
}

static void siradan_bagimsizlik(Kontrol *k, Yontem yontem)
{
    enum { GENISLIK = 24, YUKSEKLIK = 14 };
    const SahneKuresi kure = {{vec3(0.0, 0.0, -4.0), 1.0}, malzeme_mat(KOYU)};
    const Sahne sahne = {.kureler = &kure,
                         .kure_sayisi = 1,
                         .gunes_yonu = vec3(0.0, 0.6, 0.8),
                         .gunes_gucu = 0.8,
                         .ortam = 0.2};
    const CizimAyari ayar = {.genislik = GENISLIK,
                             .yukseklik = YUKSEKLIK,
                             .izgara = 3,
                             .sekme = 2,
                             .yontem = yontem,
                             .is_parcacigi = 1};
    Kamera kamera = {0};
    KONTROL(k, kamera_kur(&kamera, vec3(0.0, 0.0, 0.0), vec3(0.0, 0.0, -1.0),
                          vec3(0.0, 1.0, 0.0), 45.0, (double)GENISLIK / YUKSEKLIK));

    uint8_t duz[GENISLIK * YUKSEKLIK * 3];
    uint8_t ters[GENISLIK * YUKSEKLIK * 3];
    goruntu_ciz(&sahne, &kamera, &ayar, duz);
    /* Sondan başa: devam ettirilen ya da iş parçacıklarına bölünen render'ın aynı
     * görüntüyü vermesi buna bağlı. */
    for (int i = GENISLIK * YUKSEKLIK - 1; i >= 0; --i) {
        const Vec3 renk = piksel_rengi(&sahne, &kamera, &ayar, i % GENISLIK, i / GENISLIK);
        ters[i * 3 + 0] = renk_bayta(renk.x);
        ters[i * 3 + 1] = renk_bayta(renk.y);
        ters[i * 3 + 2] = renk_bayta(renk.z);
    }
    KONTROL(k, memcmp(duz, ters, sizeof duz) == 0);
}

/* Kaç iş parçacığı kullanılırsa kullanılsın görüntü bayt bayt aynı olmalı ve kimse
 * kendi satırının dışına yazmamalı. Yarış durumu her çalışmada görünmez, o yüzden
 * her sayı defalarca deneniyor. */
static void is_parcaciklari(Kontrol *k, Yontem yontem)
{
    enum { GENISLIK = 24, EN_COK_YUKSEKLIK = 37, PAY = 64, TEKRAR = 15 };
    enum { EN_COK_BAYT = GENISLIK * EN_COK_YUKSEKLIK * 3 };
    const SahneKuresi kureler[] = {
        {{vec3(-0.8, 0.0, -4.0), 1.0}, malzeme_parlak(ACIK, 0.5)},
        {{vec3(0.9, 0.0, -3.5), 0.8}, malzeme_cam(1.5)},
    };
    const Sahne sahne = {.kureler = kureler,
                         .kure_sayisi = 2,
                         .gunes_yonu = vec3(0.0, 0.6, 0.8),
                         .gunes_gucu = 0.8,
                         .ortam = 0.2};

    /* Satır sayısı iş parçacığı sayısından az, ona bölünmeyen ve çok olan. */
    const int yukseklikler[] = {1, 3, EN_COK_YUKSEKLIK};
    for (int h = 0; h < 3; ++h) {
        CizimAyari ayar = {.genislik = GENISLIK,
                           .yukseklik = yukseklikler[h],
                           .izgara = 2,
                           .sekme = 4,
                           .yontem = yontem,
                           .is_parcacigi = 1};
        Kamera kamera = {0};
        KONTROL(k, kamera_kur(&kamera, vec3(0.0, 0.0, 0.0), vec3(0.0, 0.0, -1.0),
                              vec3(0.0, 1.0, 0.0), 45.0, (double)GENISLIK / ayar.yukseklik));
        const size_t bayt = (size_t)GENISLIK * (size_t)ayar.yukseklik * 3;
        uint8_t tek[EN_COK_BAYT];
        goruntu_ciz(&sahne, &kamera, &ayar, tek);

        /* Yalnızca istenen satırlar yazılır; render parça parça buna dayanıyor. */
        uint8_t parca[EN_COK_BAYT];
        memset(parca, 0xA5, sizeof parca);
        const int ilk = ayar.yukseklik / 3;
        const int son = ayar.yukseklik - ayar.yukseklik / 4;
        const size_t ilk_bayt = (size_t)ilk * GENISLIK * 3;
        const size_t son_bayt = (size_t)son * GENISLIK * 3;
        satirlari_ciz(&sahne, &kamera, &ayar, ilk, son, parca);
        KONTROL(k, memcmp(parca + ilk_bayt, tek + ilk_bayt, son_bayt - ilk_bayt) == 0);
        int disarida = 0;
        for (size_t i = 0; i < sizeof parca; ++i) {
            disarida += (i < ilk_bayt || i >= son_bayt) && parca[i] != 0xA5;
        }
        KONTROL(k, disarida == 0);

        for (int n = 1; n <= EN_COK_IS_PARCACIGI; ++n) {
            ayar.is_parcacigi = n;
            int farkli = 0;
            int tasan = 0;
            for (int t = 0; t < TEKRAR; ++t) {
                uint8_t tampon[PAY + EN_COK_BAYT + PAY];
                memset(tampon, 0xA5, sizeof tampon);
                goruntu_ciz(&sahne, &kamera, &ayar, tampon + PAY);
                farkli += memcmp(tampon + PAY, tek, bayt) != 0;
                for (size_t i = 0; i < PAY; ++i) {
                    tasan += tampon[i] != 0xA5 || tampon[PAY + bayt + i] != 0xA5;
                }
            }
            KONTROL(k, farkli == 0);
            KONTROL(k, tasan == 0);
        }
    }
}

static void sekme_ayari(Kontrol *k)
{
    /* Ayardaki sekme sayısı ışına ulaşmalı: karşılıklı iki yarı aynada 3 sekme,
     * rengin 1 - 0.5^4 katını verir. Üstteki ayna kameranın yukarısında. */
    const Malzeme yari = malzeme_parlak(ACIK, 0.5);
    const SahneDuzlemi aynalar[] = {
        {{vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)}, yari, yari, 1.0, 0.0},
        {{vec3(0.0, 20.0, 0.0), vec3(0.0, 1.0, 0.0)}, yari, yari, 1.0, 0.0},
    };
    const Sahne sahne = {.duzlemler = aynalar, .duzlem_sayisi = 2, .ortam = 1.0};
    const CizimAyari ayar = {.genislik = 1, .yukseklik = 1, .izgara = 2, .sekme = 3};
    const Kamera kamera = tepeden_bakan(k, &ayar, 0.0, 0.0);
    KONTROL(k, yakin(piksel_rengi(&sahne, &kamera, &ayar, 0, 0),
                     vec3_olcekle(ACIK, 1.0 - 0.0625)));
}

static void yontem_ve_poz(Kontrol *k)
{
    /* Güneşsiz zemin, sekme 0: hızlı yöntem ortam payını gösterir, path tracing'de
     * ise ışığa ulaşan yol olmadığı için sonuç siyahtır. */
    const SahneDuzlemi zemin = iki_renkli_zemin();
    const Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1, .ortam = 1.0};
    CizimAyari ayar = {.genislik = 1, .yukseklik = 1, .izgara = 2};
    const Kamera kamera = tepeden_bakan(k, &ayar, 500.0, 500.0);
    KONTROL(k, yakin(piksel_rengi(&sahne, &kamera, &ayar, 0, 0), ACIK));
    ayar.poz = 1.0;
    KONTROL(k, yakin(piksel_rengi(&sahne, &kamera, &ayar, 0, 0), vec3_olcekle(ACIK, 2.0)));
    ayar.poz = -2.0;
    KONTROL(k, yakin(piksel_rengi(&sahne, &kamera, &ayar, 0, 0), vec3_olcekle(ACIK, 0.25)));
    ayar.yontem = YONTEM_YOL;
    KONTROL(k, yakin(piksel_rengi(&sahne, &kamera, &ayar, 0, 0), vec3(0.0, 0.0, 0.0)));
}

int main(void)
{
    Kontrol k = {0};
    ortalama(&k);
    titretme(&k);
    siradan_bagimsizlik(&k, YONTEM_HIZLI);
    siradan_bagimsizlik(&k, YONTEM_YOL);
    is_parcaciklari(&k, YONTEM_HIZLI);
    is_parcaciklari(&k, YONTEM_YOL);
    yontem_ve_poz(&k);
    sekme_ayari(&k);
    return kontrol_bitir(&k, "cizim");
}
