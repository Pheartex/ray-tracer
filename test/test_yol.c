#include "kontrol.h"
#include "yol.h"

#define TOLERANS 1e-12

static const Vec3 KUM = {0.8, 0.6, 0.3};
static const Vec3 TUGLA = {0.7, 0.2, 0.1};

static double fark(Vec3 a, Vec3 b)
{
    return vec3_uzunluk(vec3_cikar(a, b));
}

static SahneDuzlemi yuzey(Vec3 normal, Malzeme malzeme)
{
    return (SahneDuzlemi){
        .duzlem = {vec3(0.0, 0.0, 0.0), normal},
        .malzeme_a = malzeme,
        .malzeme_b = malzeme,
        .kare_boyu = 1.0,
    };
}

static Vec3 ortalama(const Sahne *sahne, Isin isin, int sekme, int adet)
{
    Rng rng = rng_kur(2026);
    Vec3 toplam = vec3(0.0, 0.0, 0.0);
    for (int i = 0; i < adet; ++i) {
        toplam = vec3_topla(toplam, yol_rengi(sahne, isin, sekme, &rng));
    }
    return vec3_olcekle(toplam, 1.0 / adet);
}

/* Gökyüzü rengi y ile doğrusal değiştiği ve kosinüs ağırlıklı yarıkürede y'nin
 * ortalaması 2/3 * normal.y olduğu için gökyüzünden gelen ışık tam olarak bilinir. */
static Vec3 gokyuzu_ortalamasi(double normal_y)
{
    return gokyuzu_rengi(NULL, vec3(0.0, 2.0 / 3.0 * normal_y, 0.0));
}

static void yarikure(Kontrol *k)
{
    enum { ADET = 100000 };
    const Vec3 normal = vec3_normalize(vec3(1.0, -2.0, 0.5));
    Rng rng = rng_kur(7);
    int hatali = 0;
    double kosinus = 0.0;
    double kare = 0.0;
    Vec3 toplam = vec3(0.0, 0.0, 0.0);
    for (int i = 0; i < ADET; ++i) {
        const Vec3 yon = yarikure_yonu(normal, &rng);
        const double c = vec3_nokta(yon, normal);
        if (c < 0.0 || fabs(vec3_uzunluk(yon) - 1.0) > TOLERANS) {
            ++hatali;
        }
        kosinus += c;
        kare += c * c;
        toplam = vec3_topla(toplam, yon);
    }
    KONTROL(k, hatali == 0);
    /* Kosinüs dağılımında ortalama 2/3 ve kareler ortalaması 1/2; yarıküreye düzgün
     * dağılsaydı 1/2 ve 1/3 çıkardı. */
    KONTROL_YAKIN(k, kosinus / ADET, 2.0 / 3.0, 0.005);
    KONTROL_YAKIN(k, kare / ADET, 0.5, 0.005);
    /* Normalin çevresinde kayırdığı bir yan olmamalı. */
    KONTROL(k, fark(vec3_olcekle(toplam, 1.0 / ADET), vec3_olcekle(normal, 2.0 / 3.0)) < 0.01);

    /* Durum 0'a gelince üretecin çıktısı da 0 olur; küredeki nokta (0, 0, 1)'e, yani
     * bu normalin tam tersine düşer. */
    Rng ters = rng_kur(0u - 0x9E3779B97F4A7C15u);
    const Vec3 asagi = vec3(0.0, 0.0, -1.0);
    KONTROL(k, fark(yarikure_yonu(asagi, &ters), asagi) == 0.0);
}

static void yalniz_gokyuzu(Kontrol *k)
{
    /* Tek düzlemde ışık en çok bir kez seker; beklenen değer renk * gökyüzü. */
    const Vec3 normaller[] = {{0.0, 1.0, 0.0}, {1.0, 0.0, 0.0}, {0.6, -0.8, 0.0}};
    for (int i = 0; i < 3; ++i) {
        const SahneDuzlemi zemin = yuzey(normaller[i], malzeme_mat(KUM));
        /* ortam bilerek dolu: path tracing onu kullanmamalı. */
        const Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1, .ortam = 1.0};
        const Isin isin = {normaller[i], vec3_olcekle(normaller[i], -1.0)};
        const Vec3 beklenen = vec3_carp(KUM, gokyuzu_ortalamasi(normaller[i].y));
        KONTROL(k, fark(ortalama(&sahne, isin, 4, 50000), beklenen) < 0.003);
        KONTROL(k, fark(ortalama(&sahne, isin, 0, 1), vec3(0.0, 0.0, 0.0)) == 0.0);
    }
}

static void gunes(Kontrol *k)
{
    const Vec3 yukari = vec3(0.0, 1.0, 0.0);
    const SahneDuzlemi zemin = yuzey(yukari, malzeme_mat(KUM));
    Sahne sahne = {.duzlemler = &zemin,
                   .duzlem_sayisi = 1,
                   .gunes_yonu = vec3(0.6, 0.8, 0.0),
                   .gunes_gucu = 1.5};
    const Isin asagi = {vec3(0.5, 1.0, 0.5), vec3(0.0, -1.0, 0.0)};

    /* Sekme yokken yalnızca doğrudan güneş kalır ve sonuç tek örnekte bile tamdır. */
    KONTROL(k, fark(ortalama(&sahne, asagi, 0, 1), vec3_olcekle(KUM, 1.5 * 0.8)) < TOLERANS);

    /* Güneşin yolunda bir küre: gölge ışını onu görmeli. */
    const SahneKuresi engel = {{vec3(0.5 + 3.0, 4.0, 0.5), 1.0}, malzeme_mat(KUM)};
    sahne.kureler = &engel;
    sahne.kure_sayisi = 1;
    KONTROL(k, fark(ortalama(&sahne, asagi, 0, 1), vec3(0.0, 0.0, 0.0)) == 0.0);
}

static void renk_sizmasi(Kontrol *k)
{
    /* Sonsuz zemin ve ona dik sonsuz duvar. Zemindeki bir noktadan çıkan ışınların
     * bakışım gereği tam yarısı duvara çarpar, yarısı gökyüzüne kaçar. Duvarın
     * rengi zemine bu yolla geçer; ortam sabiti kullanan yöntem bunu gösteremez. */
    const double guc = 1.5;
    const double kosinus = sqrt(0.5);
    const SahneDuzlemi yuzeyler[] = {
        yuzey(vec3(0.0, 1.0, 0.0), malzeme_mat(KUM)),
        yuzey(vec3(1.0, 0.0, 0.0), malzeme_mat(TUGLA)),
    };
    const Sahne sahne = {.duzlemler = yuzeyler,
                         .duzlem_sayisi = 2,
                         .gunes_yonu = vec3(kosinus, kosinus, 0.0),
                         .gunes_gucu = guc};
    const Isin asagi = {vec3(3.0, 1.0, 0.0), vec3(0.0, -1.0, 0.0)};

    const Vec3 dogrudan = vec3_olcekle(KUM, guc * kosinus);
    const Vec3 duvardan = vec3_olcekle(vec3_carp(KUM, TUGLA), 0.5 * guc * kosinus);
    const Vec3 gokten = vec3_olcekle(vec3_carp(KUM, gokyuzu_ortalamasi(1.0)), 0.5);
    const Vec3 beklenen = vec3_topla(dogrudan, vec3_topla(duvardan, gokten));
    KONTROL(k, fark(ortalama(&sahne, asagi, 1, 100000), beklenen) < 0.005);
}

static void ayna_ve_cam(Kontrol *k)
{
    const Isin egik = {vec3(0.0, 1.0, 0.0), vec3(0.6, -0.8, 0.0)};
    const Vec3 yukari = vec3(0.0, 1.0, 0.0);
    const Vec3 yansiyan = gokyuzu_rengi(NULL, vec3(0.6, 0.8, 0.0));

    /* Kusursuz aynada şansa kalan bir şey yok. */
    const SahneDuzlemi ayna = yuzey(yukari, malzeme_parlak(KUM, 1.0));
    const Sahne aynali = {.duzlemler = &ayna, .duzlem_sayisi = 1};
    KONTROL(k, fark(ortalama(&aynali, egik, 1, 1), yansiyan) < TOLERANS);

    const SahneDuzlemi yari = yuzey(yukari, malzeme_parlak(KUM, 0.25));
    const Sahne yarili = {.duzlemler = &yari, .duzlem_sayisi = 1};
    const Vec3 beklenen =
        vec3_karistir(vec3_carp(KUM, gokyuzu_ortalamasi(1.0)), yansiyan, 0.25);
    KONTROL(k, fark(ortalama(&yarili, egik, 2, 50000), beklenen) < 0.005);

    /* Camda iki ışını da izleyen yöntemin sonucu, birini rastgele seçenin
     * ortalamasıyla aynı olmalı. */
    const SahneKuresi kure = {{vec3(0.0, 0.0, -3.0), 1.0}, malzeme_cam(1.5)};
    const Sahne camli = {.kureler = &kure, .kure_sayisi = 1};
    for (int i = 0; i < 4; ++i) {
        const Isin isin = {vec3(0.0, 0.0, 0.0), vec3_normalize(vec3(0.0, 0.1 * i, -1.0))};
        KONTROL(k, fark(ortalama(&camli, isin, 5, 20000), isin_rengi(&camli, isin, 5)) < 0.01);
    }
}

/* Her yandan aynı ışık gelirken gri boyalı parlak yüzeyde iki yol da aynı ışığı getirir.
 * Olasılıklar ve paylar birbirini tam karşılıyorsa sonuç şansa hiç bağlı kalmaz. */
static void parlak_yuzey(Kontrol *k)
{
    enum { ADET = 2000 };
    static const double YANSITMA[] = {0.0, 0.02, 0.16, 0.6, 0.92, 1.0};
    static const double GRI[] = {0.0, 0.05, 0.5, 1.0};
    const Hava duz = {.ufuk = {1.0, 1.0, 1.0}, .tepe = {1.0, 1.0, 1.0}, .gunes = {1.0, 1.0, 1.0}};
    const Isin egik = {vec3(0.0, 1.0, 0.0), vec3(0.6, -0.8, 0.0)};
    Rng rng = rng_kur(11);
    for (int i = 0; i < 6; ++i) {
        const double r = YANSITMA[i];
        for (int j = 0; j < 4; ++j) {
            const Vec3 gri = vec3(GRI[j], GRI[j], GRI[j]);
            const SahneDuzlemi zemin = yuzey(vec3(0.0, 1.0, 0.0), malzeme_parlak(gri, r));
            const Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1, .hava = &duz};
            const double beklenen = r + (1.0 - r) * GRI[j];
            int hatali = 0;
            for (int n = 0; n < ADET; ++n) {
                const Vec3 renk = yol_rengi(&sahne, egik, 2, &rng);
                /* Koşul ters yazılı ki NaN da hata sayılsın; siyah boyada 0/0 riski var. */
                hatali += !(fark(renk, vec3(beklenen, beklenen, beklenen)) < TOLERANS);
            }
            KONTROL(k, hatali == 0);
        }

        /* Renkli boyada kanallar ayrışır ama hiçbir yol gelenden parlak dönmemeli; yoksa
         * görüntüde tek tek parlayan pikseller çıkar. Ortalama her kanalda doğru. */
        const Vec3 mavi = vec3(0.0, 0.2, 0.9);
        const SahneDuzlemi zemin = yuzey(vec3(0.0, 1.0, 0.0), malzeme_parlak(mavi, r));
        const Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1, .hava = &duz};
        double en_parlak = 0.0;
        for (int n = 0; n < ADET; ++n) {
            const Vec3 renk = yol_rengi(&sahne, egik, 2, &rng);
            en_parlak = fmax(en_parlak, fmax(renk.x, fmax(renk.y, renk.z)));
        }
        KONTROL(k, en_parlak <= 1.0 + TOLERANS);
        const Vec3 beklenen = vec3_karistir(mavi, vec3(1.0, 1.0, 1.0), r);
        KONTROL(k, fark(ortalama(&sahne, egik, 2, 50000), beklenen) < 0.01);
    }
}

/* n örneklik ortalamanın, çok sayıda bağımsız denemedeki standart sapması. */
static double gurultu(const Sahne *sahne, Isin isin, int n)
{
    enum { DENEME = 4000 };
    Rng rng = rng_kur((uint64_t)n);
    double toplam = 0.0;
    double kare = 0.0;
    for (int d = 0; d < DENEME; ++d) {
        double x = 0.0;
        for (int i = 0; i < n; ++i) {
            x += yol_rengi(sahne, isin, 4, &rng).x;
        }
        x /= n;
        toplam += x;
        kare += x * x;
    }
    const double ort = toplam / DENEME;
    return sqrt(kare / DENEME - ort * ort);
}

static void ornek_gurultu(Kontrol *k)
{
    /* Gürültü örnek sayısının kareköküyle azalır: 4 kat örnek, yarı gürültü. */
    const SahneDuzlemi zemin = yuzey(vec3(0.0, 1.0, 0.0), malzeme_mat(KUM));
    const Sahne sahne = {.duzlemler = &zemin, .duzlem_sayisi = 1};
    const Isin asagi = {vec3(0.5, 1.0, 0.5), vec3(0.0, -1.0, 0.0)};
    const double dort = gurultu(&sahne, asagi, 4);
    const double onalti = gurultu(&sahne, asagi, 16);
    KONTROL(k, dort > 0.0);
    KONTROL_YAKIN(k, dort / onalti, 2.0, 0.15);
}

/* Path tracing renkli güneşi, renkli gökyüzünü ve dalgalı yansımayı da kullanmalı. Üç
 * durumda da sonuç rastgele sayıya bağlı değil. */
static void hava_ve_dalga(Kontrol *k)
{
    const Hava hava = {.ufuk = {1.0, 0.5, 0.1}, .tepe = {0.0, 0.4, 0.9}, .gunes = {1.0, 0.6, 0.3}};
    const Vec3 renk = vec3(0.5, 0.8, 0.9);
    SahneDuzlemi su = {.duzlem = {vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)},
                       .malzeme_a = malzeme_mat(renk), .malzeme_b = malzeme_mat(renk),
                       .kare_boyu = 1.0, .dalga = 0.05};
    const Sahne sahne = {.duzlemler = &su, .duzlem_sayisi = 1, .gunes_yonu = vec3(0.6, 0.8, 0.0),
                         .gunes_gucu = 1.5, .hava = &hava};
    const Isin isin = {vec3(0.0, 1.0, 0.0), vec3(0.8, -0.6, 0.0)};
    Rng rng = rng_kur(5);

    /* Sekme 0: mat yüzeyde yalnızca güneşin payı kalır; dalga onu etkilemez. */
    const Vec3 mat = vec3_carp(renk, vec3_olcekle(hava.gunes, 1.5 * 0.8));
    KONTROL(k, vec3_uzunluk(vec3_cikar(yol_rengi(&sahne, isin, 0, &rng), mat)) <= 1e-12);

    su.malzeme_a = su.malzeme_b = malzeme_parlak(renk, 1.0);
    Carpma c;
    KONTROL(k, sahne_kesis(&sahne, isin, 0.0, (double)INFINITY, &c));
    const Vec3 yansiyan = gokyuzu_rengi(&hava, vec3_yansit(isin.yon, c.yansima_normali));
    KONTROL(k, vec3_uzunluk(vec3_cikar(yol_rengi(&sahne, isin, 1, &rng), yansiyan)) <= 1e-12);
    const Vec3 durgun = gokyuzu_rengi(&hava, vec3_yansit(isin.yon, c.normal));
    KONTROL(k, vec3_uzunluk(vec3_cikar(durgun, yansiyan)) > 1e-4);
}

int main(void)
{
    Kontrol k = {0};
    yarikure(&k);
    yalniz_gokyuzu(&k);
    gunes(&k);
    renk_sizmasi(&k);
    ayna_ve_cam(&k);
    parlak_yuzey(&k);
    ornek_gurultu(&k);
    hava_ve_dalga(&k);
    return kontrol_bitir(&k, "yol");
}
