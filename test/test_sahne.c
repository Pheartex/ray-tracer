#include "dalga.h"
#include "kontrol.h"
#include "sahne.h"

#include <string.h>

#define TOLERANS 1e-12

static bool yakin(Vec3 a, Vec3 b)
{
    return vec3_uzunluk(vec3_cikar(a, b)) <= TOLERANS;
}

static void gokyuzu(Kontrol *k)
{
    KONTROL(k, yakin(gokyuzu_rengi(NULL, vec3(0.0, 1.0, 0.0)), vec3(0.5, 0.7, 1.0)));
    KONTROL(k, yakin(gokyuzu_rengi(NULL, vec3(0.0, -1.0, 0.0)), vec3(1.0, 1.0, 1.0)));

    /* Ufukta renk tam ortada ve hangi yöne dönüldüğünden bağımsız. */
    const Vec3 ufuk = vec3(0.75, 0.85, 1.0);
    KONTROL(k, yakin(gokyuzu_rengi(NULL, vec3(1.0, 0.0, 0.0)), ufuk));
    KONTROL(k, yakin(gokyuzu_rengi(NULL, vec3(0.0, 0.0, -1.0)), ufuk));
    KONTROL(k, yakin(gokyuzu_rengi(NULL, vec3(-0.6, 0.0, 0.8)), ufuk));
}

static void en_yakin_carpma(Kontrol *k)
{
    const Isin isin = {vec3(0.0, 0.0, 0.0), vec3(0.0, 0.0, -1.0)};
    const SahneKuresi yakindaki = {{vec3(0.0, 0.0, -5.0), 1.0}, malzeme_mat(vec3(1.0, 0.0, 0.0))};
    const SahneKuresi uzaktaki = {{vec3(0.0, 0.0, -9.0), 1.0}, malzeme_mat(vec3(0.0, 1.0, 0.0))};
    const SahneKuresi arkadaki = {{vec3(0.0, 0.0, 2.0), 1.0}, malzeme_mat(vec3(0.0, 0.0, 1.0))};

    /* Aynı küreler üç ayrı sırada: en yakın olan başta, ortada ve sonda. */
    const SahneKuresi siralar[3][3] = {
        {yakindaki, uzaktaki, arkadaki},
        {arkadaki, yakindaki, uzaktaki},
        {uzaktaki, arkadaki, yakindaki},
    };
    for (int i = 0; i < 3; ++i) {
        /* ortam = 1: aydınlanma devre dışı, yalnızca hangi kürenin seçildiği görülür. */
        const Sahne sahne = {.kureler = siralar[i], .kure_sayisi = 3, .ortam = 1.0};
        Carpma carpma = {0};
        KONTROL(k, sahne_kesis(&sahne, isin, 0.0, (double)INFINITY, &carpma));
        KONTROL(k, carpma.t == 4.0);
        KONTROL(k, yakin(carpma.malzeme.renk, yakindaki.malzeme.renk));
        KONTROL(k, yakin(carpma.nokta, vec3(0.0, 0.0, -4.0)));
        KONTROL(k, yakin(isin_rengi(&sahne, isin, 0), yakindaki.malzeme.renk));

        /* Aralık küreye aynen iletilmeli; gölge ışını buna dayanacak. */
        KONTROL(k, sahne_kesis(&sahne, isin, 7.0, (double)INFINITY, &carpma));
        KONTROL(k, carpma.t == 8.0);
        KONTROL(k, !sahne_kesis(&sahne, isin, 0.0, 3.0, &carpma));
        KONTROL(k, carpma.t == 8.0);
    }
}

static void bos_ve_iskalayan(Kontrol *k)
{
    const Isin isin = {vec3(0.0, 0.0, 0.0), vec3(0.0, 0.6, -0.8)};
    const SahneKuresi kure = {{vec3(0.0, 0.0, -5.0), 1.0}, malzeme_mat(vec3(1.0, 0.0, 0.0))};
    const Sahne bos = {0};
    const Sahne iskalanan = {.kureler = &kure, .kure_sayisi = 1};
    Carpma carpma = {0};

    KONTROL(k, !sahne_kesis(&bos, isin, 0.0, (double)INFINITY, &carpma));
    KONTROL(k, yakin(isin_rengi(&bos, isin, 0), gokyuzu_rengi(NULL, isin.yon)));
    KONTROL(k, yakin(isin_rengi(&iskalanan, isin, 0), gokyuzu_rengi(NULL, isin.yon)));
}

static const Vec3 ACIK = {0.9, 0.9, 0.9};
static const Vec3 KOYU = {0.1, 0.2, 0.3};

static SahneDuzlemi zemin_kur(double kare_boyu)
{
    return (SahneDuzlemi){
        .duzlem = {vec3(0.0, -1.0, 0.0), vec3(0.0, 1.0, 0.0)},
        .malzeme_a = malzeme_mat(ACIK),
        .malzeme_b = malzeme_mat(KOYU),
        .kare_boyu = kare_boyu,
    };
}

static void normal_yonu(Kontrol *k)
{
    const SahneKuresi kure = {{vec3(0.0, 0.0, 0.0), 2.0}, malzeme_mat(vec3(1.0, 1.0, 1.0))};
    const Sahne kureli = {.kureler = &kure, .kure_sayisi = 1};
    const Vec3 eksi_z = vec3(0.0, 0.0, -1.0);
    const Vec3 arti_z = vec3(0.0, 0.0, 1.0);
    Carpma carpma = {0};

    /* Dışarıdan ve içeriden aynı yöne giden ışın: normal ikisinde de ışına karşı. */
    KONTROL(k, sahne_kesis(&kureli, (Isin){vec3(0.0, 0.0, 5.0), eksi_z}, 0.0, (double)INFINITY,
                           &carpma));
    KONTROL(k, yakin(carpma.normal, arti_z));
    KONTROL(k, carpma.disaridan);
    KONTROL(k, sahne_kesis(&kureli, (Isin){vec3(0.0, 0.0, 0.0), eksi_z}, 0.0, (double)INFINITY,
                           &carpma));
    KONTROL(k, yakin(carpma.nokta, vec3(0.0, 0.0, -2.0)));
    KONTROL(k, yakin(carpma.normal, arti_z));
    KONTROL(k, !carpma.disaridan);

    const SahneDuzlemi zemin = zemin_kur(1.0);
    const Sahne zeminli = {.duzlemler = &zemin, .duzlem_sayisi = 1};
    const Vec3 yukari = vec3(0.0, 1.0, 0.0);
    const Vec3 asagi = vec3(0.0, -1.0, 0.0);
    KONTROL(k, sahne_kesis(&zeminli, (Isin){vec3(0.0, 4.0, 0.0), asagi}, 0.0, (double)INFINITY,
                           &carpma));
    KONTROL(k, yakin(carpma.normal, yukari));
    KONTROL(k, sahne_kesis(&zeminli, (Isin){vec3(0.0, -4.0, 0.0), yukari}, 0.0,
                           (double)INFINITY, &carpma));
    KONTROL(k, yakin(carpma.normal, asagi));
}

static void lambert(Kontrol *k)
{
    const SahneDuzlemi zemin = zemin_kur(1.0);
    const Isin isin = {vec3(0.5, 0.0, 0.5), vec3(0.0, -1.0, 0.0)};

    /* Güneşin normalle yaptığı açı ve beklenen kosinüs. 60 derece, yanlışlıkla sinüs
     * kullanan kodu ayırt eder; 90'dan büyükler negatif ışığın kırpıldığını sınar. */
    const struct {
        Vec3 gunes;
        double kosinus;
    } durumlar[] = {
        {vec3(0.0, 1.0, 0.0), 1.0},
        {vec3(sqrt(0.75), 0.5, 0.0), 0.5},
        {vec3(0.0, 0.6, -0.8), 0.6},
        {vec3(1.0, 0.0, 0.0), 0.0},
        {vec3(0.8, -0.6, 0.0), 0.0},
        {vec3(0.0, -1.0, 0.0), 0.0},
    };
    for (size_t i = 0; i < sizeof durumlar / sizeof durumlar[0]; ++i) {
        const double ortamlar[] = {0.0, 0.25};
        for (int j = 0; j < 2; ++j) {
            const Sahne sahne = {.duzlemler = &zemin,
                                 .duzlem_sayisi = 1,
                                 .gunes_yonu = durumlar[i].gunes,
                                 .gunes_gucu = 1.0 - ortamlar[j], .ortam = ortamlar[j]};
            const double isik = ortamlar[j] + (1.0 - ortamlar[j]) * durumlar[i].kosinus;
            KONTROL(k, yakin(isin_rengi(&sahne, isin, 0), vec3_olcekle(ACIK, isik)));
        }
    }
}

static Vec3 zemin_rengi(double kare_boyu, double x, double z)
{
    const SahneDuzlemi zemin = zemin_kur(kare_boyu);
    const Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1, .ortam = 1.0};
    return isin_rengi(&sahne, (Isin){vec3(x, 2.0, z), vec3(0.0, -1.0, 0.0)}, 0);
}

static void damali_zemin(Kontrol *k)
{
    /* Orijinin dört yanı: (int) kırpması kullanan kod burada dört kareyi aynı
     * renge boyar. */
    KONTROL(k, yakin(zemin_rengi(1.0, 0.5, 0.5), ACIK));
    KONTROL(k, yakin(zemin_rengi(1.0, -0.5, 0.5), KOYU));
    KONTROL(k, yakin(zemin_rengi(1.0, 0.5, -0.5), KOYU));
    KONTROL(k, yakin(zemin_rengi(1.0, -0.5, -0.5), ACIK));

    /* Negatif tarafta da tek ve çift kareler düzgün sıralanmalı. */
    for (int i = -4; i <= 4; ++i) {
        const Vec3 beklenen = (i + 4) % 2 == 0 ? ACIK : KOYU;
        KONTROL(k, yakin(zemin_rengi(1.0, i + 0.5, 0.5), beklenen));
        KONTROL(k, yakin(zemin_rengi(1.0, 0.5, i + 0.5), beklenen));
    }

    KONTROL(k, yakin(zemin_rengi(2.0, 1.5, 0.5), ACIK));
    KONTROL(k, yakin(zemin_rengi(2.0, 2.5, 0.5), KOYU));

    /* int'e sığmayan uzaklık: 3 trilyon çift, bir fazlası tek kare. */
    KONTROL(k, yakin(zemin_rengi(1.0, 3e12 + 0.5, 0.5), ACIK));
    KONTROL(k, yakin(zemin_rengi(1.0, 3e12 + 1.5, 0.5), KOYU));
}

static void kure_ve_zemin(Kontrol *k)
{
    const SahneDuzlemi zemin = zemin_kur(1.0);
    const Vec3 kirmizi = vec3(1.0, 0.0, 0.0);
    const Isin asagi = {vec3(0.5, 5.0, 0.5), vec3(0.0, -1.0, 0.0)};
    const SahneKuresi ustte = {{vec3(0.5, 1.0, 0.5), 1.0}, malzeme_mat(kirmizi)};
    const SahneKuresi altta = {{vec3(0.5, -4.0, 0.5), 1.0}, malzeme_mat(kirmizi)};

    Sahne sahne = {.kureler = &ustte,
                   .kure_sayisi = 1,
                   .duzlemler = &zemin,
                   .duzlem_sayisi = 1,
                   .ortam = 1.0};
    KONTROL(k, yakin(isin_rengi(&sahne, asagi, 0), kirmizi));
    sahne.kureler = &altta;
    KONTROL(k, yakin(isin_rengi(&sahne, asagi, 0), ACIK));
}

#define GRI vec3(0.8, 0.8, 0.8)
#define GOLGE_ORTAMI 0.25

/* Gölge testlerinde desen sonucu karıştırmasın diye zemin tek renk. */
static SahneDuzlemi duz_zemin(double y)
{
    return (SahneDuzlemi){
        .duzlem = {vec3(0.0, y, 0.0), vec3(0.0, 1.0, 0.0)},
        .malzeme_a = malzeme_mat(GRI),
        .malzeme_b = malzeme_mat(GRI),
        .kare_boyu = 1.0,
    };
}

/* Zeminin (y = -1) x, z noktasına hemen üstünden bakar; araya küre girmez. */
static bool zemin_golgede(const Sahne *sahne, double x, double z)
{
    const Isin isin = {vec3(x, -0.9, z), vec3(0.0, -1.0, 0.0)};
    return yakin(isin_rengi(sahne, isin, 0), vec3_olcekle(GRI, GOLGE_ORTAMI));
}

static void golge_yeri(Kontrol *k)
{
    const SahneDuzlemi zemin = duz_zemin(-1.0);
    const SahneKuresi kure = {{vec3(0.0, 3.0, 0.0), 1.0}, malzeme_mat(GRI)};
    Sahne sahne = {.kureler = &kure,
                   .kure_sayisi = 1,
                   .duzlemler = &zemin,
                   .duzlem_sayisi = 1,
                   .gunes_gucu = 1.0 - GOLGE_ORTAMI, .ortam = GOLGE_ORTAMI};

    /* Güneş tam tepede: gölge küreyle aynı yarıçapta bir daire. */
    sahne.gunes_yonu = vec3(0.0, 1.0, 0.0);
    KONTROL(k, zemin_golgede(&sahne, 0.0, 0.0));
    KONTROL(k, zemin_golgede(&sahne, 0.99, 0.0));
    KONTROL(k, zemin_golgede(&sahne, 0.0, -0.99));
    KONTROL(k, !zemin_golgede(&sahne, 1.01, 0.0));
    KONTROL(k, !zemin_golgede(&sahne, 0.0, -1.01));

    /* Güneş yatık: merkez zeminden 4 yüksekte, gölge güneşin tersine 4*0.6/0.8 = 3
     * kayar ve x yönünde 1/0.8 = 1.25'e uzar. Kürenin tam altı aydınlıktır. */
    sahne.gunes_yonu = vec3(0.6, 0.8, 0.0);
    KONTROL(k, zemin_golgede(&sahne, -3.0, 0.0));
    KONTROL(k, zemin_golgede(&sahne, -4.24, 0.0));
    KONTROL(k, zemin_golgede(&sahne, -1.76, 0.0));
    KONTROL(k, !zemin_golgede(&sahne, -4.26, 0.0));
    KONTROL(k, !zemin_golgede(&sahne, -1.74, 0.0));
    KONTROL(k, !zemin_golgede(&sahne, 0.0, 0.0));
    KONTROL(k, !zemin_golgede(&sahne, 3.0, 0.0));
}

static void golge_yapan(Kontrol *k)
{
    const SahneDuzlemi zemin = duz_zemin(-1.0);
    const Vec3 tepe = vec3(0.0, 1.0, 0.0);

    /* Güneşin ters tarafındaki küre, ışının doğrusu üzerinde olsa da gölge yapmaz. */
    const SahneKuresi altta = {{vec3(0.0, -4.0, 0.0), 1.0}, malzeme_mat(GRI)};
    const Sahne alttan = {.kureler = &altta,
                          .kure_sayisi = 1,
                          .duzlemler = &zemin,
                          .duzlem_sayisi = 1,
                          .gunes_yonu = tepe,
                          .gunes_gucu = 1.0 - GOLGE_ORTAMI, .ortam = GOLGE_ORTAMI};
    KONTROL(k, !zemin_golgede(&alttan, 0.0, 0.0));

    /* Engel dizinin başında da sonunda da olsa bulunmalı. */
    const SahneKuresi iki[] = {
        {{vec3(-5.0, 3.0, 0.0), 1.0}, malzeme_mat(GRI)},
        {{vec3(5.0, 3.0, 0.0), 1.0}, malzeme_mat(GRI)},
    };
    const Sahne ikili = {.kureler = iki,
                         .kure_sayisi = 2,
                         .duzlemler = &zemin,
                         .duzlem_sayisi = 1,
                         .gunes_yonu = tepe,
                         .gunes_gucu = 1.0 - GOLGE_ORTAMI, .ortam = GOLGE_ORTAMI};
    KONTROL(k, zemin_golgede(&ikili, -5.0, 0.0));
    KONTROL(k, zemin_golgede(&ikili, 5.0, 0.0));
    KONTROL(k, !zemin_golgede(&ikili, 0.0, 0.0));

    /* Düzlem de gölge yapar. Tavan zemine çok yakın: epsilon bu aralıktan büyük
     * olsaydı ışık aradan sızardı. */
    const SahneDuzlemi tavanli[] = {duz_zemin(-1.0), duz_zemin(-1.0 + 1e-4)};
    const Sahne kapali = {.duzlemler = tavanli,
                          .duzlem_sayisi = 2,
                          .gunes_yonu = tepe,
                          .gunes_gucu = 1.0 - GOLGE_ORTAMI, .ortam = GOLGE_ORTAMI};
    const Isin aradan = {vec3(0.3, -1.0 + 5e-5, 0.3), vec3(0.0, -1.0, 0.0)};
    KONTROL(k, yakin(isin_rengi(&kapali, aradan, 0), vec3_olcekle(GRI, GOLGE_ORTAMI)));

    /* Engel aralığın dışındaysa engel değildir; nokta ışık eklenirse gerekecek. */
    const Isin yukari = {vec3(5.0, -1.0, 0.0), tepe};
    KONTROL(k, sahne_engel_var(&ikili, yukari, 0.1, 3.5));
    KONTROL(k, !sahne_engel_var(&ikili, yukari, 0.1, 2.5));
    KONTROL(k, !sahne_engel_var(&ikili, yukari, 5.5, (double)INFINITY));
}

static Ucgen ucgen(Kontrol *k, Vec3 a, Vec3 b, Vec3 c)
{
    Ucgen u = {0};
    KONTROL(k, ucgen_kur(&u, a, b, c));
    return u;
}

/* Dışbükey tek cisim kendi üzerine gölge düşüremez: güneşe bakan her nokta aydınlık
 * olmalı. Tek noktayı denemek yetmez, yuvarlama hatası noktadan noktaya değişir. */
static void kendine_golge(Kontrol *k)
{
    const Vec3 gunes = vec3_normalize(vec3(-0.6, 1.0, 0.5));
    const Vec3 kaynak = vec3(0.3, 0.8, 0.5);
    const SahneKuresi kure = {{vec3(0.1, -0.2, -5.0), 1.0}, malzeme_mat(GRI)};
    const SahneDuzlemi zemin = duz_zemin(-1.0);
    /* Sekizyüzlü: üçgenlerden kurulu dışbükey cisim. */
    Ucgen sekizyuzlu[8];
    for (int i = 0; i < 8; ++i) {
        const double x = i & 1 ? -1.0 : 1.0;
        const double y = i & 2 ? -1.0 : 1.0;
        const double z = i & 4 ? -1.0 : 1.0;
        const Vec3 uc_x = vec3_topla(kure.kure.merkez, vec3(x, 0.0, 0.0));
        const Vec3 uc_y = vec3_topla(kure.kure.merkez, vec3(0.0, y, 0.0));
        const Vec3 uc_z = vec3_topla(kure.kure.merkez, vec3(0.0, 0.0, z));
        sekizyuzlu[i] = x * y * z > 0.0 ? ucgen(k, uc_x, uc_y, uc_z) : ucgen(k, uc_y, uc_x, uc_z);
    }
    const SahneModeli model = {sekizyuzlu, 8, NULL, malzeme_mat(GRI)};
    Sahne sahneler[] = {
        {.kureler = &kure, .kure_sayisi = 1, .gunes_yonu = gunes},
        {.duzlemler = &zemin, .duzlem_sayisi = 1, .gunes_yonu = gunes},
        {.modeller = &model, .model_sayisi = 1, .gunes_yonu = gunes},
    };

    for (int s = 0; s < 3; ++s) {
        sahneler[s].gunes_gucu = 1.0 - GOLGE_ORTAMI;
        sahneler[s].ortam = GOLGE_ORTAMI;
        int aydinlik = 0;
        int benek = 0;
        for (int i = 0; i < 100; ++i) {
            for (int j = 0; j < 100; ++j) {
                const Vec3 yon = vec3(-0.35 + 0.007 * i, -0.5 + 0.007 * j, -1.0);
                const Isin isin = {kaynak, vec3_normalize(yon)};
                Carpma carpma;
                if (!sahne_kesis(&sahneler[s], isin, 0.0, (double)INFINITY, &carpma)) {
                    continue;
                }
                const double kosinus = vec3_nokta(carpma.normal, gunes);
                if (kosinus <= 0.0) {
                    continue;
                }
                ++aydinlik;
                const double isik = GOLGE_ORTAMI + (1.0 - GOLGE_ORTAMI) * kosinus;
                if (!yakin(isin_rengi(&sahneler[s], isin, 0), vec3_olcekle(GRI, isik))) {
                    ++benek;
                }
            }
        }
        /* Işınlar cismi ıskalasaydı benek sayısı da boşuna 0 çıkardı. */
        KONTROL(k, aydinlik > 1000);
        KONTROL(k, benek == 0);
    }
}

static SahneDuzlemi parlak_zemin(double y, Vec3 renk, double yansitma)
{
    SahneDuzlemi zemin = duz_zemin(y);
    zemin.malzeme_a = malzeme_parlak(renk, yansitma);
    zemin.malzeme_b = zemin.malzeme_a;
    return zemin;
}

static void ayna(Kontrol *k)
{
    const Vec3 kirmizi = vec3(1.0, 0.0, 0.0);
    const SahneDuzlemi zemin = parlak_zemin(-1.0, GRI, 1.0);
    const Isin isin = {vec3(0.0, 0.0, 0.0), vec3(0.6, -0.8, 0.0)};
    Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1, .ortam = 1.0};

    /* Kusursuz ayna kendi rengini hiç göstermez, yalnızca yansıyan yöndekini. */
    KONTROL(k, yakin(isin_rengi(&sahne, isin, 1), gokyuzu_rengi(NULL, vec3(0.6, 0.8, 0.0))));

    /* Işın zemine x = 0.75'te çarpıp yukarı sekiyor; 5 birim sonra (3.75, 3) olur. */
    const SahneKuresi yolda = {{vec3(3.75, 3.0, 0.0), 1.0}, malzeme_mat(kirmizi)};
    sahne.kureler = &yolda;
    sahne.kure_sayisi = 1;
    KONTROL(k, yakin(isin_rengi(&sahne, isin, 1), kirmizi));

    /* Yansıma, yüzeyin aydınlanmasıyla verilen oranda karışır. */
    const SahneDuzlemi yari = parlak_zemin(-1.0, GRI, 0.25);
    sahne.duzlemler = &yari;
    KONTROL(k, yakin(isin_rengi(&sahne, isin, 1), vec3_karistir(GRI, kirmizi, 0.25)));

    /* Hak kalmadıysa yansıyan pay siyah; mat yüzey bundan etkilenmez. */
    KONTROL(k, yakin(isin_rengi(&sahne, isin, 0), vec3_olcekle(GRI, 0.75)));
    const SahneDuzlemi mat = duz_zemin(-1.0);
    sahne.duzlemler = &mat;
    KONTROL(k, yakin(isin_rengi(&sahne, isin, 0), GRI));
}

static void sekme_siniri(Kontrol *k)
{
    /* Karşılıklı iki yarı ayna, dik gelen ışın sonsuza dek aralarında kalır. Her
     * yüzey kendi renginin yarısını ekler: n sekmede toplam (1 - 0.5^(n+1)) * renk. */
    const SahneDuzlemi yarilar[] = {parlak_zemin(-1.0, GRI, 0.5), parlak_zemin(1.0, GRI, 0.5)};
    const Sahne sahne = {.duzlemler = yarilar, .duzlem_sayisi = 2, .ortam = 1.0};
    const Isin asagi = {vec3(0.5, 0.0, 0.5), vec3(0.0, -1.0, 0.0)};
    double kalan = 0.5;
    for (int n = 0; n <= 10; ++n) {
        KONTROL(k, yakin(isin_rengi(&sahne, asagi, n), vec3_olcekle(GRI, 1.0 - kalan)));
        kalan *= 0.5;
    }

    /* Kusursuz aynalar arasında hiç ışık yok; önemli olan özyinelemenin bitmesi. */
    const SahneDuzlemi aynalar[] = {parlak_zemin(-1.0, GRI, 1.0), parlak_zemin(1.0, GRI, 1.0)};
    const Sahne sonsuz = {.duzlemler = aynalar, .duzlem_sayisi = 2, .ortam = 1.0};
    KONTROL(k, yakin(isin_rengi(&sonsuz, asagi, 1000), vec3(0.0, 0.0, 0.0)));
}

/* Yalnız duran ayna küreye dışarıdan gelen ışın tek sekmede gökyüzüne gider. Kendi
 * yüzeyine yeniden çarparsa rengi değişir. */
static void aynanin_kendine_carpmasi(Kontrol *k)
{
    const SahneKuresi kure = {{vec3(0.1, -0.2, -5.0), 1.0}, malzeme_parlak(GRI, 1.0)};
    const Sahne sahne = {.kureler = &kure, .kure_sayisi = 1, .ortam = 1.0};
    int carpan = 0;
    int yanlis = 0;
    for (int i = 0; i < 100; ++i) {
        for (int j = 0; j < 100; ++j) {
            const Isin isin = {vec3(0.0, 0.0, 0.0),
                               vec3_normalize(vec3(-0.2 + 0.004 * i, -0.24 + 0.004 * j, -1.0))};
            Carpma carpma;
            if (!sahne_kesis(&sahne, isin, 0.0, (double)INFINITY, &carpma)) {
                continue;
            }
            ++carpan;
            const Vec3 beklenen = gokyuzu_rengi(NULL, vec3_yansit(isin.yon, carpma.normal));
            if (!yakin(isin_rengi(&sahne, isin, 5), beklenen)) {
                ++yanlis;
            }
        }
    }
    KONTROL(k, carpan > 1000);
    KONTROL(k, yanlis == 0);
}

static SahneDuzlemi cam_yuzey(double y, double disa_bakan)
{
    SahneDuzlemi yuzey = duz_zemin(y);
    yuzey.duzlem.normal = vec3(0.0, disa_bakan, 0.0);
    yuzey.malzeme_a = malzeme_cam(1.5);
    yuzey.malzeme_b = yuzey.malzeme_a;
    return yuzey;
}

static void camdan_cikis(Kontrol *k)
{
    /* Kaynak camın içinde: üstte cam-hava yüzeyi, altta mat zemin. */
    const SahneDuzlemi duzlemler[] = {cam_yuzey(0.0, 1.0), duz_zemin(-2.0)};
    const Sahne sahne = {.duzlemler = duzlemler, .duzlem_sayisi = 2, .ortam = 1.0};
    const Vec3 kaynak = vec3(0.0, -1.0, 0.0);

    /* sin = 0.8, sınır açının (0.667) üstünde: gökyüzünden hiç ışık sızmamalı. */
    const Isin yatik = {kaynak, vec3(0.8, 0.6, 0.0)};
    KONTROL(k, yakin(isin_rengi(&sahne, yatik, 1), GRI));

    /* sin = 0.6, sınırın altında: havada 0.9'a kırılır. Yansıma oranı havadaki açıdan
     * hesaplanmalı; camdaki açı 0.04, havadaki 0.18 verir. */
    const double havadaki = sqrt(1.0 - 0.81);
    const Isin dikce = {kaynak, vec3(0.6, 0.8, 0.0)};
    const Vec3 beklenen =
        vec3_karistir(gokyuzu_rengi(NULL, vec3(0.9, havadaki, 0.0)), GRI, schlick(havadaki, 1.5));
    KONTROL(k, yakin(isin_rengi(&sahne, dikce, 1), beklenen));

    KONTROL(k, yakin(isin_rengi(&sahne, dikce, 0), vec3(0.0, 0.0, 0.0)));
}

static void cam_levha(Kontrol *k)
{
    /* Paralel yüzlü levhadan çıkan her ışın girişe paraleldir: aşağı ya da yukarı.
     * İçerideki j. çarpmada (1-f)^2 f^(j-1) kadarı dışarı çıkar. */
    const SahneDuzlemi yuzler[] = {cam_yuzey(0.0, 1.0), cam_yuzey(-1.0, -1.0)};
    const Sahne sahne = {.duzlemler = yuzler, .duzlem_sayisi = 2, .ortam = 1.0};
    const Isin isin = {vec3(0.0, 2.0, 0.0), vec3(0.6, -0.8, 0.0)};
    const Vec3 alt = gokyuzu_rengi(NULL, isin.yon);
    const Vec3 ust = gokyuzu_rengi(NULL, vec3(0.6, 0.8, 0.0));
    const double f = schlick(0.8, 1.5);

    for (int sekme = 1; sekme <= 8; ++sekme) {
        Vec3 beklenen = vec3_olcekle(ust, f);
        double pay = (1.0 - f) * (1.0 - f);
        for (int j = 1; j < sekme; ++j) {
            beklenen = vec3_topla(beklenen, vec3_olcekle(j % 2 == 1 ? alt : ust, pay));
            pay *= f;
        }
        KONTROL(k, yakin(isin_rengi(&sahne, isin, sekme), beklenen));
    }
}

/* Küreye giren ışının içerideki her çarpması aynı açıyla olur; çıkış yönleri gökkuşağı
 * hesabındaki sapma açılarıyla bilinir: 2(a - b) + j(pi - 2b). Beklenen değer böylece
 * vektörlerle değil açılarla, koddan bağımsız hesaplanıyor. */
static void cam_kure(Kontrol *k)
{
    enum { SEKME = 6 };
    const double indis = 1.5;
    const SahneKuresi kure = {{vec3(0.1, -0.2, -5.0), 1.0}, malzeme_cam(indis)};
    const Sahne sahne = {.kureler = &kure, .kure_sayisi = 1, .ortam = 1.0};
    int carpan = 0;
    int yanlis = 0;

    for (int i = 0; i < 60; ++i) {
        for (int n = 0; n < 60; ++n) {
            const Isin isin = {vec3(0.0, 0.0, 0.0),
                               vec3_normalize(vec3(-0.2 + 0.0067 * i, -0.24 + 0.0067 * n, -1.0))};
            double t = 0.0;
            if (!kure_kesis(&kure.kure, isin, 0.0, (double)INFINITY, &t)) {
                continue;
            }
            const Vec3 merkeze = vec3_cikar(kure.kure.merkez, isin_nokta(isin, t));
            const Vec3 yana =
                vec3_cikar(merkeze, vec3_olcekle(isin.yon, vec3_nokta(merkeze, isin.yon)));
            const double sinus = vec3_uzunluk(yana);
            if (sinus < 1e-6) {
                continue;
            }
            ++carpan;
            const Vec3 merkez_yani = vec3_olcekle(yana, 1.0 / sinus);
            const double kosinus = vec3_nokta(merkeze, isin.yon);
            const double a = atan2(sinus, kosinus);
            const double b = asin(sinus / indis);
            const double f = schlick(kosinus, indis);

            /* Dış yansıma merkezden uzağa, kırılanlar merkeze doğru döner. */
            Vec3 beklenen = vec3(0.0, 0.0, 0.0);
            double pay = f;
            double sapma = -(PI - 2.0 * a);
            for (int j = 0; j < SEKME; ++j) {
                const Vec3 yon = vec3_topla(vec3_olcekle(isin.yon, cos(sapma)),
                                            vec3_olcekle(merkez_yani, sin(sapma)));
                beklenen = vec3_topla(beklenen, vec3_olcekle(gokyuzu_rengi(NULL, yon), pay));
                pay = j == 0 ? (1.0 - f) * (1.0 - f) : pay * f;
                sapma = j == 0 ? 2.0 * (a - b) : sapma + PI - 2.0 * b;
            }
            if (vec3_uzunluk(vec3_cikar(isin_rengi(&sahne, isin, SEKME), beklenen)) > 1e-9) {
                ++yanlis;
            }
        }
    }
    KONTROL(k, carpan > 1000);
    KONTROL(k, yanlis == 0);
}

/* z sabit bir düzlemde, eksenin çevresini kaplayan ve +z'ye bakan üçgen. */
static Ucgen karsidaki(Kontrol *k, double z)
{
    return ucgen(k, vec3(-3.0, -3.0, z), vec3(3.0, -3.0, z), vec3(0.0, 3.0, z));
}

static void model_derinligi(Kontrol *k)
{
    const Isin isin = {vec3(0.0, 0.0, 0.0), vec3(0.0, 0.0, -1.0)};
    const Vec3 kure_rengi = vec3(1.0, 0.0, 0.0);
    const Vec3 duvar_rengi = vec3(0.0, 1.0, 0.0);
    const Vec3 on_rengi = vec3(0.0, 0.0, 1.0);
    const Vec3 arka_rengi = vec3(1.0, 1.0, 0.0);
    const SahneKuresi kure = {{vec3(0.0, 0.0, -5.0), 1.0}, malzeme_mat(kure_rengi)};
    const SahneDuzlemi duvar = {{vec3(0.0, 0.0, -8.0), vec3(0.0, 0.0, 1.0)},
                                malzeme_mat(duvar_rengi), malzeme_mat(duvar_rengi), 1.0, 0.0};

    /* Küre 4, duvar 8 uzakta. Modelin yakın üçgeni sırayla hepsinin önünde, arada ve
     * hepsinin arkasında; dizideki yeri sonucu değiştirmemeli. */
    const struct {
        double uzaklik;
        bool kureli;
        Vec3 beklenen;
    } durumlar[] = {
        {3.0, true, on_rengi},
        {6.0, true, kure_rengi},
        {6.0, false, on_rengi},
        {9.0, false, duvar_rengi},
    };
    for (size_t i = 0; i < sizeof durumlar / sizeof durumlar[0]; ++i) {
        const double z = -durumlar[i].uzaklik;
        const Ucgen on[] = {karsidaki(k, z - 0.25), karsidaki(k, z), karsidaki(k, z - 0.5)};
        const Ucgen arka = karsidaki(k, -20.0);
        const SahneModeli modeller[2][2] = {
            {{on, 3, NULL, malzeme_mat(on_rengi)}, {&arka, 1, NULL, malzeme_mat(arka_rengi)}},
            {{&arka, 1, NULL, malzeme_mat(arka_rengi)}, {on, 3, NULL, malzeme_mat(on_rengi)}},
        };
        for (int s = 0; s < 2; ++s) {
            const Sahne sahne = {.kureler = &kure,
                                 .kure_sayisi = durumlar[i].kureli ? 1 : 0,
                                 .duzlemler = &duvar,
                                 .duzlem_sayisi = 1,
                                 .modeller = modeller[s],
                                 .model_sayisi = 2,
                                 .ortam = 1.0};
            KONTROL(k, yakin(isin_rengi(&sahne, isin, 0), durumlar[i].beklenen));
            Carpma carpma = {0};
            KONTROL(k, sahne_kesis(&sahne, isin, 0.0, (double)INFINITY, &carpma));
            if (yakin(durumlar[i].beklenen, on_rengi)) {
                KONTROL_YAKIN(k, carpma.t, durumlar[i].uzaklik, TOLERANS);
            }
        }
    }
}

static void model_normali(Kontrol *k)
{
    const Ucgen u = karsidaki(k, -2.0);
    const SahneModeli model = {&u, 1, NULL, malzeme_mat(GRI)};
    const Sahne sahne = {.modeller = &model, .model_sayisi = 1};
    const Vec3 arti_z = vec3(0.0, 0.0, 1.0);
    const Vec3 eksi_z = vec3(0.0, 0.0, -1.0);
    Carpma carpma = {0};
    KONTROL(k, sahne_kesis(&sahne, (Isin){vec3(0.0, 0.0, 0.0), eksi_z}, 0.0, (double)INFINITY,
                           &carpma));
    KONTROL(k, yakin(carpma.normal, arti_z) && carpma.disaridan);
    KONTROL(k, yakin(carpma.nokta, vec3(0.0, 0.0, -2.0)));
    KONTROL(k, sahne_kesis(&sahne, (Isin){vec3(0.0, 0.0, -5.0), arti_z}, 0.0, (double)INFINITY,
                           &carpma));
    KONTROL(k, yakin(carpma.normal, eksi_z) && !carpma.disaridan);
}

static void model_golgesi(Kontrol *k)
{
    /* Gölgenin yarısını birinci, yarısını ikinci modelin son üçgeni yapıyor. */
    const Ucgen uzakta = ucgen(k, vec3(50.0, 2.0, 0.0), vec3(51.0, 2.0, 0.0), vec3(50.0, 2.0, 1.0));
    const Vec3 arka = vec3(0.0, 2.0, -1.0);
    const Vec3 on = vec3(0.0, 2.0, 1.0);
    const Ucgen sol[] = {uzakta, ucgen(k, arka, vec3(-2.0, 2.0, 0.0), on)};
    const Ucgen sag[] = {uzakta, ucgen(k, arka, vec3(2.0, 2.0, 0.0), on)};
    const SahneModeli modeller[] = {{sol, 2, NULL, malzeme_mat(GRI)},
                                    {sag, 2, NULL, malzeme_mat(GRI)}};
    const SahneDuzlemi zemin = duz_zemin(-1.0);
    const Sahne sahne = {.duzlemler = &zemin,
                         .duzlem_sayisi = 1,
                         .modeller = modeller,
                         .model_sayisi = 2,
                         .gunes_yonu = vec3(0.6, 0.8, 0.0),
                         .gunes_gucu = 1.0 - GOLGE_ORTAMI,
                         .ortam = GOLGE_ORTAMI};
    /* 3 birim yukarıdaki üçgenlerin gölgesi x'te 3*0.6/0.8 = 2.25 geriye kayar. */
    KONTROL(k, zemin_golgede(&sahne, -2.25, 0.0));
    KONTROL(k, zemin_golgede(&sahne, -4.2, 0.0));
    KONTROL(k, zemin_golgede(&sahne, -0.3, 0.0));
    KONTROL(k, !zemin_golgede(&sahne, -4.3, 0.0));
    KONTROL(k, !zemin_golgede(&sahne, -0.2, 0.0));
    KONTROL(k, zemin_golgede(&sahne, -1.25, 0.49));
    KONTROL(k, !zemin_golgede(&sahne, -1.25, 0.51));

    const Isin yukari = {vec3(0.5, 0.0, 0.0), vec3(0.0, 1.0, 0.0)};
    KONTROL(k, sahne_engel_var(&sahne, yukari, 0.0, 2.1));
    KONTROL(k, !sahne_engel_var(&sahne, yukari, 0.0, 1.9));
}

static void model_cam(Kontrol *k)
{
    /* Aynı cam levha iki kez: sonsuz düzlemlerle ve büyük üçgenlerle. */
    const SahneDuzlemi yuzler[] = {cam_yuzey(0.0, 1.0), cam_yuzey(-1.0, -1.0)};
    const Ucgen ucgenler[] = {
        ucgen(k, vec3(-99.0, 0.0, 99.0), vec3(99.0, 0.0, 99.0), vec3(0.0, 0.0, -99.0)),
        ucgen(k, vec3(-99.0, -1.0, 99.0), vec3(0.0, -1.0, -99.0), vec3(99.0, -1.0, 99.0)),
    };
    const SahneModeli model = {ucgenler, 2, NULL, malzeme_cam(1.5)};
    const Sahne duzlemli = {.duzlemler = yuzler, .duzlem_sayisi = 2};
    const Sahne modelli = {.modeller = &model, .model_sayisi = 1};
    for (int i = 0; i < 10; ++i) {
        const Isin isin = {vec3(0.0, 2.0, 0.0), vec3_normalize(vec3(0.3 * i, -1.0, 0.1 * i))};
        const Vec3 beklenen = isin_rengi(&duzlemli, isin, 8);
        KONTROL(k, vec3_uzunluk(vec3_cikar(isin_rengi(&modelli, isin, 8), beklenen)) < 1e-9);
    }
}

/* Renkli güneş ve gökyüzü: her kanal kendi değerini taşımalı. */
static void hava_renkleri(Kontrol *k)
{
    const Hava hava = {.ufuk = {1.2, 0.7, 0.4}, .tepe = {0.1, 0.3, 0.8}, .gunes = {1.0, 0.6, 0.3}};
    KONTROL(k, yakin(gokyuzu_rengi(&hava, vec3(1.0, 0.0, 0.0)), hava.ufuk));
    KONTROL(k, yakin(gokyuzu_rengi(&hava, vec3(0.0, -1.0, 0.0)), hava.ufuk));
    KONTROL(k, yakin(gokyuzu_rengi(&hava, vec3(0.0, 1.0, 0.0)), hava.tepe));
    KONTROL(k, yakin(gokyuzu_rengi(&hava, vec3(sqrt(1.0 - 0.0625), 0.25, 0.0)),
                     vec3_karistir(hava.ufuk, hava.tepe, 0.5)));

    const Vec3 renk = vec3(0.5, 0.8, 0.9);
    SahneDuzlemi zemin = {.duzlem = {vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)},
                          .malzeme_a = malzeme_mat(renk),
                          .malzeme_b = malzeme_mat(renk),
                          .kare_boyu = 1.0};
    Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1, .gunes_yonu = vec3(0.6, 0.8, 0.0),
                   .gunes_gucu = 1.5, .ortam = 0.1};
    const Isin isin = {vec3(0.0, 1.0, 0.0), vec3(0.8, -0.6, 0.0)};
    /* Beyaz güneş, sonra renkli güneş. Ortam payı renksiz kalır. */
    KONTROL(k, yakin(isin_rengi(&sahne, isin, 0), vec3_olcekle(renk, 0.1 + 1.5 * 0.8)));
    sahne.hava = &hava;
    KONTROL(k, yakin(isin_rengi(&sahne, isin, 0),
                     vec3_carp(renk, vec3(0.1 + 1.2 * 1.0, 0.1 + 1.2 * 0.6, 0.1 + 1.2 * 0.3))));
    /* Yansıyan ve kaçan ışınlar da aynı havayı görür. */
    zemin.malzeme_a = zemin.malzeme_b = malzeme_parlak(renk, 1.0);
    KONTROL(k, yakin(isin_rengi(&sahne, isin, 1), gokyuzu_rengi(&hava, vec3(0.8, 0.6, 0.0))));
    sahne.duzlem_sayisi = 0;
    KONTROL(k, yakin(isin_rengi(&sahne, isin, 1), hava.ufuk));
}

static void dalgali_su(Kontrol *k)
{
    const Hava hava = {.ufuk = {1.0, 0.5, 0.0}, .tepe = {0.0, 0.5, 1.0}, .gunes = {1.0, 1.0, 1.0}};
    const Malzeme ayna = malzeme_parlak(GRI, 1.0);
    SahneDuzlemi su = {.duzlem = {vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)},
                       .malzeme_a = ayna, .malzeme_b = ayna, .kare_boyu = 1.0};
    const SahneKuresi kure = {{vec3(0.0, 0.5, -30.0), 1.0}, ayna};
    const Sahne sahne = {.kureler = &kure, .kure_sayisi = 1, .duzlemler = &su,
                         .duzlem_sayisi = 1, .gunes_yonu = vec3(0.0, 1.0, 0.0), .hava = &hava};
    int kirilan = 0;
    for (int i = 0; i < 50; ++i) {
        const Isin isin = {vec3(0.1 * i, 1.0, 0.0), vec3(0.6, -0.8, 0.0)};
        Carpma c;
        su.dalga = 0.0;
        KONTROL(k, sahne_kesis(&sahne, isin, 0.0, (double)INFINITY, &c));
        KONTROL(k, memcmp(&c.normal, &c.yansima_normali, sizeof c.normal) == 0);

        /* Dalga yansımayı kırar ama yüzeyin kendi normaline dokunmaz. */
        su.dalga = 0.05;
        KONTROL(k, sahne_kesis(&sahne, isin, 0.0, (double)INFINITY, &c));
        KONTROL(k, yakin(c.normal, vec3(0.0, 1.0, 0.0)));
        KONTROL(k, yakin(c.yansima_normali,
                         dalga_normali(vec3(0.0, 1.0, 0.0), c.nokta, isin.yon, 0.05)));
        kirilan += !yakin(c.yansima_normali, c.normal);
        KONTROL(k, yakin(isin_rengi(&sahne, isin, 1),
                         gokyuzu_rengi(&hava, vec3_yansit(isin.yon, c.yansima_normali))));
    }
    KONTROL(k, kirilan == 50);

    /* Suyun önündeki kürenin normali dalgalanmaz. */
    Carpma c;
    const Isin kureye = {vec3(0.2, 0.7, 0.0), vec3(0.0, 0.0, -1.0)};
    KONTROL(k, sahne_kesis(&sahne, kureye, 0.0, (double)INFINITY, &c));
    KONTROL(k, memcmp(&c.normal, &c.yansima_normali, sizeof c.normal) == 0);

    /* Suyun önündeki modelin normali de: ışın önce suyu, sonra daha yakındaki üçgeni
     * bulur ve suyun dalgası üçgene taşmamalı. */
    Ucgen ucgen;
    KONTROL(k, ucgen_kur(&ucgen, vec3(-9.0, 0.5, 9.0), vec3(9.0, 0.5, 9.0), vec3(0.0, 0.5, -9.0)));
    const SahneModeli model = {&ucgen, 1, NULL, ayna};
    Sahne modelli = sahne;
    modelli.modeller = &model;
    modelli.model_sayisi = 1;
    const Isin asagi = {vec3(0.0, 1.0, 0.0), vec3(0.6, -0.8, 0.0)};
    KONTROL(k, sahne_kesis(&modelli, asagi, 0.0, (double)INFINITY, &c));
    KONTROL_YAKIN(k, c.nokta.y, 0.5, 1e-12);
    KONTROL(k, memcmp(&c.normal, &c.yansima_normali, sizeof c.normal) == 0);
}

int main(void)
{
    Kontrol k = {0};
    gokyuzu(&k);
    en_yakin_carpma(&k);
    bos_ve_iskalayan(&k);
    normal_yonu(&k);
    lambert(&k);
    damali_zemin(&k);
    kure_ve_zemin(&k);
    golge_yeri(&k);
    golge_yapan(&k);
    kendine_golge(&k);
    ayna(&k);
    sekme_siniri(&k);
    aynanin_kendine_carpmasi(&k);
    camdan_cikis(&k);
    cam_levha(&k);
    cam_kure(&k);
    model_derinligi(&k);
    model_normali(&k);
    model_golgesi(&k);
    model_cam(&k);
    hava_renkleri(&k);
    dalgali_su(&k);
    return kontrol_bitir(&k, "sahne");
}
