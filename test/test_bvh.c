#include "bvh.h"
#include "cizim.h"
#include "kontrol.h"
#include "rng.h"

#include <string.h>

#define SONSUZ ((double)INFINITY)

static Vec3 rastgele(Rng *rng, double sinir)
{
    const double x = rng_birim(rng);
    const double y = rng_birim(rng);
    const double z = rng_birim(rng);
    return vec3_olcekle(vec3(2.0 * x - 1.0, 2.0 * y - 1.0, 2.0 * z - 1.0), sinir);
}

static int secim(Rng *rng, int adet)
{
    return (int)(rng_birim(rng) * adet);
}

/* Boyları çok farklı, iç içe geçen rastgele üçgenler. */
static void corba(Ucgen *ucgenler, int sayi, Rng *rng)
{
    for (int i = 0; i < sayi;) {
        const double boy = i % 10 == 0 ? 2.0 : 0.2;
        const Vec3 yer = rastgele(rng, 3.0);
        const Vec3 a = vec3_topla(yer, rastgele(rng, boy));
        const Vec3 b = vec3_topla(yer, rastgele(rng, boy));
        const Vec3 c = vec3_topla(yer, rastgele(rng, boy));
        i += ucgen_kur(&ucgenler[i], a, b, c);
    }
}

enum { LEVHA = 6, LEVHA_UCGENI = 3 * 2 * LEVHA * LEVHA };

/* Üç eksene dik birer karelenmiş levha. Kutuları kalınlıksız, köşeleri tam sayı: kutu
 * testindeki 0 * sonsuz gibi uç durumları ancak böyle düzenli bir model tetikler. */
static void levhalar(Kontrol *k, Ucgen *ucgenler)
{
    int n = 0;
    for (int eksen = 0; eksen < 3; ++eksen) {
        for (int i = 0; i < LEVHA; ++i) {
            for (int j = 0; j < LEVHA; ++j) {
                Vec3 kose[4];
                for (int s = 0; s < 4; ++s) {
                    const double u = i + (s == 1 || s == 2) - LEVHA / 2;
                    const double v = j + (s >= 2) - LEVHA / 2;
                    kose[s] = eksen == 0   ? vec3(1.0, u, v)
                              : eksen == 1 ? vec3(u, 1.0, v)
                                           : vec3(u, v, 1.0);
                }
                KONTROL(k, ucgen_kur(&ucgenler[n++], kose[0], kose[1], kose[2]));
                KONTROL(k, ucgen_kur(&ucgenler[n++], kose[0], kose[2], kose[3]));
            }
        }
    }
}

static const Ucgen *tek_tek(const Bvh *bvh, size_t sayi, Isin isin, double t_min, double t_max,
                            double *t)
{
    const Ucgen *bulunan = NULL;
    for (size_t i = 0; i < sayi; ++i) {
        if (ucgen_kesis(&bvh->ucgenler[i], isin, t_min, t_max, &t_max)) {
            bulunan = &bvh->ucgenler[i];
            *t = t_max;
        }
    }
    return bulunan;
}

typedef struct {
    int carpan;
    int iskalayan;
    int farkli;
} Kiyas;

static void kiyasla(Kiyas *kiyas, const Bvh *bvh, size_t sayi, Isin isin, double t_min,
                    double t_max)
{
    double beklenen_t = -1.0;
    double t = -1.0;
    const Ucgen *beklenen = tek_tek(bvh, sayi, isin, t_min, t_max, &beklenen_t);
    const Ucgen *bulunan = bvh_kesis(bvh, isin, t_min, t_max, &t);
    /* t bitine kadar aynı olmalı. Üçgenin kendisi yalnızca iki üçgen tam aynı uzaklıktaysa
     * farklı çıkabilir; hangisinin önce denendiği sıraya bağlı. */
    const bool ayni = t == beklenen_t && (bulunan == NULL) == (beklenen == NULL) &&
                      bvh_engel_var(bvh, isin, t_min, t_max) == (beklenen != NULL);
    kiyas->farkli += !ayni;
    kiyas->carpan += beklenen != NULL;
    kiyas->iskalayan += beklenen == NULL;
}

static void rastgele_isinlar(Kiyas *kiyas, const Bvh *bvh, size_t sayi, int adet, Rng *rng)
{
    for (int i = 0; i < adet; ++i) {
        /* Her dört ışından biri çok uzaktan geliyor: yuvarlama hatası uzaklıkla büyür. */
        Vec3 kaynak = rastgele(rng, i % 4 == 0 ? 3000.0 : 5.0);
        Vec3 hedef = rastgele(rng, 3.0);
        const Ucgen *u = &bvh->ucgenler[secim(rng, (int)sayi)];
        /* Kutu sınırları köşe ve kenarlardan geçer: oralara nişan al. */
        if (i % 3 == 1) {
            hedef = u->a;
        } else if (i % 3 == 2) {
            hedef = vec3_karistir(u->b, u->c, rng_birim(rng));
        }
        if (i % 16 == 5) {
            kaynak = vec3_topla(u->a, vec3(0.0, 0.0, 4.0));
        }
        const Isin isin = {kaynak, vec3_normalize(vec3_cikar(hedef, kaynak))};
        const double t_min = i % 5 == 0 ? 3.0 * rng_birim(rng) : 1e-6;
        const double t_max = i % 5 <= 1 ? 6.0 * rng_birim(rng) : SONSUZ;
        kiyasla(kiyas, bvh, sayi, isin, t_min, t_max);
    }
}

static void tek_tekle_ayni(Kontrol *k)
{
    enum { EN_COK = 2000 };
    static Ucgen ucgenler[EN_COK];
    const int boylar[] = {1, 2, 3, 5, 17, 300, EN_COK};
    Rng rng = rng_kur(21);
    Kiyas kiyas = {0};
    for (size_t b = 0; b < sizeof boylar / sizeof boylar[0]; ++b) {
        const size_t sayi = (size_t)boylar[b];
        corba(ucgenler, boylar[b], &rng);
        Bvh bvh;
        KONTROL(k, bvh_kur(&bvh, ucgenler, sayi));
        rastgele_isinlar(&kiyas, &bvh, sayi, 6000, &rng);
        bvh_birak(&bvh);
        KONTROL(k, bvh.dugumler == NULL && bvh.dugum_sayisi == 0);
        bvh_birak(&bvh);
    }
    KONTROL(k, kiyas.farkli == 0);
    KONTROL(k, kiyas.carpan > 5000);
    KONTROL(k, kiyas.iskalayan > 5000);
}

/* kayma: model bütünüyle eksi koordinatlardayken de kutu payı kaybolmamalı. */
static void eksene_paralel_isinlar(Kontrol *k, double kayma)
{
    const Vec3 yer = vec3(kayma, kayma, kayma);
    Ucgen ucgenler[LEVHA_UCGENI];
    levhalar(k, ucgenler);
    for (int i = 0; i < LEVHA_UCGENI; ++i) {
        Ucgen *u = &ucgenler[i];
        KONTROL(k, ucgen_kur(u, vec3_topla(u->a, yer), vec3_topla(u->b, yer),
                             vec3_topla(u->c, yer)));
    }
    Bvh bvh;
    KONTROL(k, bvh_kur(&bvh, ucgenler, LEVHA_UCGENI));

    /* Kaynaklar tam ve yarım sayılarda: ışın karelerin kenarlarından ve levhaların
     * düzleminden geçer. -0.0'ın tersi eksi sonsuzdur, o yüzden ayrıca deneniyor. */
    const double yonler[] = {0.0, -0.0, 1.0, -1.0};
    Kiyas kiyas = {0};
    for (int x = -8; x <= 8; ++x) {
        for (int y = -8; y <= 8; ++y) {
            for (int z = -8; z <= 8; z += 3) {
                for (int n = 0; n < 64; ++n) {
                    const Vec3 yon = vec3(yonler[n % 4], yonler[n / 4 % 4], yonler[n / 16]);
                    if (vec3_uzunluk_kare(yon) > 0.0) {
                        const Vec3 kaynak = vec3_topla(yer, vec3(0.5 * x, 0.5 * y, 0.5 * z));
                        const Isin isin = {kaynak, vec3_normalize(yon)};
                        kiyasla(&kiyas, &bvh, LEVHA_UCGENI, isin, 0.0, SONSUZ);
                    }
                }
            }
        }
    }
    KONTROL(k, kiyas.farkli == 0);
    KONTROL(k, kiyas.carpan > 5000);
    KONTROL(k, kiyas.iskalayan > 5000);
    bvh_birak(&bvh);
}

static void aralik(Kontrol *k)
{
    Ucgen u[2];
    for (int i = 0; i < 2; ++i) {
        const double z = i == 0 ? -4.0 : -9.0;
        KONTROL(k, ucgen_kur(&u[i], vec3(-1.0, -1.0, z), vec3(1.0, -1.0, z), vec3(0.0, 1.0, z)));
    }
    Bvh bvh;
    KONTROL(k, bvh_kur(&bvh, u, 2));
    const Isin isin = {vec3(0.0, 0.0, 0.0), vec3(0.0, 0.0, -1.0)};
    double t = -1.0;
    KONTROL(k, bvh_kesis(&bvh, isin, 0.0, 4.0, &t) == NULL && t == -1.0);
    KONTROL(k, bvh_kesis(&bvh, isin, 9.0, SONSUZ, &t) == NULL && t == -1.0);
    KONTROL(k, !bvh_engel_var(&bvh, isin, 4.0, 9.0));
    KONTROL(k, bvh_engel_var(&bvh, isin, 4.0, 9.1));
    KONTROL(k, bvh_kesis(&bvh, isin, 0.0, SONSUZ, &t) != NULL && t == 4.0);
    KONTROL(k, bvh_kesis(&bvh, isin, 4.0, SONSUZ, &t) != NULL && t == 9.0);
    const Isin bozuk = {isin.kaynak, vec3((double)NAN, (double)NAN, (double)NAN)};
    KONTROL(k, bvh_kesis(&bvh, bozuk, 0.0, SONSUZ, &t) == NULL);
    bvh_birak(&bvh);
}

typedef struct {
    size_t dugum;
    size_t ucgen;
    int derinlik;
    int tasan;
    double maliyet;
} Yapi;

static bool icinde(Vec3 p, Kutu kutu)
{
    return p.x >= kutu.en_az.x && p.y >= kutu.en_az.y && p.z >= kutu.en_az.z &&
           p.x <= kutu.en_cok.x && p.y <= kutu.en_cok.y && p.z <= kutu.en_cok.z;
}

static double alan(Kutu kutu)
{
    const Vec3 b = vec3_cikar(kutu.en_cok, kutu.en_az);
    return b.x * b.y + b.y * b.z + b.z * b.x;
}

/* Ağacı gezer. Soldan sağa gezilince yapraklar diziyi baştan sona boşluksuz kaplamalı. */
static void gez(const Bvh *bvh, size_t no, int derinlik, Yapi *yapi)
{
    const BvhDugum *d = &bvh->dugumler[no];
    ++yapi->dugum;
    yapi->derinlik = derinlik > yapi->derinlik ? derinlik : yapi->derinlik;
    const double test_sayisi = d->sayi > 0 ? (double)d->sayi : 1.0;
    yapi->maliyet += test_sayisi * alan(d->kutu) / alan(bvh->dugumler[0].kutu);
    if (d->sayi == 0) {
        for (size_t c = d->ilk; c < d->ilk + 2; ++c) {
            const Kutu cocuk = bvh->dugumler[c].kutu;
            yapi->tasan += !icinde(cocuk.en_az, d->kutu) || !icinde(cocuk.en_cok, d->kutu);
            gez(bvh, c, derinlik + 1, yapi);
        }
        return;
    }
    yapi->tasan += d->ilk != yapi->ucgen;
    yapi->ucgen += d->sayi;
    for (size_t i = d->ilk; i < d->ilk + d->sayi; ++i) {
        const Ucgen *u = &bvh->ucgenler[i];
        yapi->tasan += !icinde(u->a, d->kutu) || !icinde(u->b, d->kutu) || !icinde(u->c, d->kutu);
    }
}

static int bayt_sirasi(const void *a, const void *b)
{
    return memcmp(a, b, sizeof(Ucgen));
}

static void yapi(Kontrol *k)
{
    enum { SAYI = 2000 };
    static Ucgen ucgenler[SAYI];
    static Ucgen asil[SAYI];
    Rng rng = rng_kur(22);
    for (int i = 0; i < SAYI;) {
        const Vec3 yer = rastgele(&rng, 5.0);
        i += ucgen_kur(&ucgenler[i], yer, vec3_topla(yer, rastgele(&rng, 0.1)),
                       vec3_topla(yer, rastgele(&rng, 0.1)));
    }
    memcpy(asil, ucgenler, sizeof asil);

    Bvh bvh;
    KONTROL(k, bvh_kur(&bvh, ucgenler, SAYI));
    Yapi y = {0};
    gez(&bvh, 0, 0, &y);
    KONTROL(k, y.tasan == 0);
    KONTROL(k, y.ucgen == SAYI);
    KONTROL(k, y.dugum == bvh.dugum_sayisi && y.dugum <= 2 * SAYI - 1);
    KONTROL(k, y.derinlik <= BVH_EN_DERIN);
    /* Sonuç doğru kalırken ağacın işe yaramaz hale gelmesini yakalar: rastgele bir
     * ışının 2000 üçgen yerine yapması beklenen test sayısı. */
    if (!(y.maliyet < 45.0)) {
        printf("  agac maliyeti %.1f\n", y.maliyet);
    }
    KONTROL(k, y.maliyet < 45.0);
    bvh_birak(&bvh);

    /* Yer değiştirirken hiçbir üçgen kaybolmamalı ya da iki kez yazılmamalı. */
    qsort(asil, SAYI, sizeof asil[0], bayt_sirasi);
    qsort(ucgenler, SAYI, sizeof ucgenler[0], bayt_sirasi);
    KONTROL(k, memcmp(asil, ucgenler, sizeof asil) == 0);
}

static void uc_modeller(Kontrol *k)
{
    enum { AYNI = 100, SARMAL = 340 };
    Rng rng = rng_kur(23);
    Kiyas kiyas = {0};

    /* Hepsi aynı yerde: hiçbir eksende bölünemez, tek yaprak kalır. */
    Ucgen ust_uste[AYNI];
    for (int i = 0; i < AYNI; ++i) {
        KONTROL(k, ucgen_kur(&ust_uste[i], vec3(0.0, 0.0, 0.0), vec3(1.0, 0.0, 0.0),
                             vec3(0.0, 1.0, 0.0)));
    }
    Bvh bvh;
    KONTROL(k, bvh_kur(&bvh, ust_uste, AYNI));
    KONTROL(k, bvh.dugum_sayisi == 1);
    rastgele_isinlar(&kiyas, &bvh, AYNI, 500, &rng);
    bvh_birak(&bvh);

    /* Her dördü bir öncekilerin sekizde biri boyda: her bölme en dıştakileri ayırır ve
     * ağaç bir zincire döner. 85 ayrı boy var; sınır olmasa derinlik 64'ü aşardı. */
    Ucgen sarmal[SARMAL];
    for (int i = 0; i < SARMAL; ++i) {
        const double boy = ldexp(1.0, -3 * (i / 4));
        const double yon = i % 4 < 2 ? boy : -boy;
        const double kay = i % 2 == 0 ? 0.0 : 0.25 * boy;
        KONTROL(k, ucgen_kur(&sarmal[i], vec3(yon, kay, 0.0), vec3(1.5 * yon, kay, 0.0),
                             vec3(yon, kay + 0.2 * boy, 0.1 * boy)));
    }
    KONTROL(k, bvh_kur(&bvh, sarmal, SARMAL));
    Yapi y = {0};
    gez(&bvh, 0, 0, &y);
    KONTROL(k, y.derinlik == BVH_EN_DERIN);
    KONTROL(k, y.tasan == 0 && y.ucgen == SARMAL);
    rastgele_isinlar(&kiyas, &bvh, SARMAL, 5000, &rng);
    KONTROL(k, kiyas.farkli == 0);
    bvh_birak(&bvh);
}

/* Asıl amaç: ağaç görüntünün tek bir pikselini bile değiştirmemeli. Gölge, yansıma,
 * cam ve path tracing ışınlarının hepsi ağaçtan geçiyor. */
static void piksel_eslesmesi(Kontrol *k)
{
    enum { SAYI = 200, GENISLIK = 32, YUKSEKLIK = 18 };
    Ucgen mat[SAYI];
    Ucgen parlak[SAYI];
    Ucgen cam[SAYI];
    Rng rng = rng_kur(24);
    corba(mat, SAYI, &rng);
    corba(parlak, SAYI, &rng);
    corba(cam, SAYI, &rng);
    Bvh agaclar[3];
    KONTROL(k, bvh_kur(&agaclar[0], mat, SAYI));
    KONTROL(k, bvh_kur(&agaclar[1], parlak, SAYI));
    KONTROL(k, bvh_kur(&agaclar[2], cam, SAYI));
    SahneModeli modeller[] = {
        {mat, SAYI, &agaclar[0], malzeme_mat(vec3(0.7, 0.3, 0.1))},
        {parlak, SAYI, &agaclar[1], malzeme_parlak(vec3(0.1, 0.4, 0.7), 0.6)},
        {cam, SAYI, &agaclar[2], malzeme_cam(1.5)},
    };
    const Sahne agacli = {.modeller = modeller,
                          .model_sayisi = 3,
                          .gunes_yonu = vec3_normalize(vec3(-0.6, 1.0, 0.5)),
                          .gunes_gucu = 0.8,
                          .ortam = 0.2};
    SahneModeli agacsiz_modeller[3];
    for (int i = 0; i < 3; ++i) {
        agacsiz_modeller[i] = modeller[i];
        agacsiz_modeller[i].bvh = NULL;
    }
    Sahne agacsiz = agacli;
    agacsiz.modeller = agacsiz_modeller;

    Kamera kamera;
    KONTROL(k, kamera_kur(&kamera, vec3(0.0, 1.0, 9.0), vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0),
                          45.0, (double)GENISLIK / YUKSEKLIK));
    for (int yontem = YONTEM_HIZLI; yontem <= YONTEM_YOL; ++yontem) {
        const CizimAyari ayar = {.genislik = GENISLIK,
                                 .yukseklik = YUKSEKLIK,
                                 .izgara = 1,
                                 .sekme = 4,
                                 .yontem = (Yontem)yontem};
        int farkli = 0;
        for (int y = 0; y < YUKSEKLIK; ++y) {
            for (int x = 0; x < GENISLIK; ++x) {
                /* 8 bitlik değer değil, yuvarlanmamış renk: küçük sapmalar da görünsün. */
                const Vec3 a = piksel_rengi(&agacli, &kamera, &ayar, x, y);
                const Vec3 b = piksel_rengi(&agacsiz, &kamera, &ayar, x, y);
                farkli += a.x != b.x || a.y != b.y || a.z != b.z;
            }
        }
        KONTROL(k, farkli == 0);
    }
    for (int i = 0; i < 3; ++i) {
        bvh_birak(&agaclar[i]);
    }
}

int main(void)
{
    Kontrol k = {0};
    tek_tekle_ayni(&k);
    eksene_paralel_isinlar(&k, 0.0);
    eksene_paralel_isinlar(&k, -20.0);
    aralik(&k);
    yapi(&k);
    uc_modeller(&k);
    piksel_eslesmesi(&k);
    return kontrol_bitir(&k, "bvh");
}
