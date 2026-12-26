#include "bvh.h"

#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

enum { KOVA_SAYISI = 16 };

/* İki çocuğun kutusunu sınamanın, bir üçgeni sınamaya oranla maliyeti. 0.5 ile 4 arası
 * ölçüldü: hız neredeyse aynı, 2'de ağaç 1'dekinden %40 küçük. */
static const double KUTU_MALIYETI = 2.0;

/* Kutular, modelin en büyük koordinatına oranla bu kadar şişirilir. Kutu testi ile
 * üçgen testi ayrı ayrı yuvarlanıyor: pay olmasa üçgenin tam kenarına gelen ışını
 * kutu testi kıl payı eleyebilir, ağaç üçgenlerin tek tek denendiği sonuçtan sapardı. */
static const double KUTU_PAYI = 1e-9;

static double kucuk(double a, double b)
{
    return a < b ? a : b;
}

static double buyuk(double a, double b)
{
    return a > b ? a : b;
}

/* Her birleştirmenin etkisiz elemanı: hiçbir noktayı içermez. */
static Kutu bos_kutu(void)
{
    const double sonsuz = (double)INFINITY;
    return (Kutu){vec3(sonsuz, sonsuz, sonsuz), vec3(-sonsuz, -sonsuz, -sonsuz)};
}

static Kutu birlestir(Kutu a, Kutu b)
{
    return (Kutu){
        vec3(kucuk(a.en_az.x, b.en_az.x), kucuk(a.en_az.y, b.en_az.y), kucuk(a.en_az.z, b.en_az.z)),
        vec3(buyuk(a.en_cok.x, b.en_cok.x), buyuk(a.en_cok.y, b.en_cok.y),
             buyuk(a.en_cok.z, b.en_cok.z)),
    };
}

static Kutu noktayi_kat(Kutu kutu, Vec3 nokta)
{
    return birlestir(kutu, (Kutu){nokta, nokta});
}

static Kutu ucgen_kutusu(const Ucgen *u)
{
    return noktayi_kat(noktayi_kat((Kutu){u->a, u->a}, u->b), u->c);
}

/* Yüzey alanının yarısı; yalnızca oranlar kullanıldığı için 2 katsayısı gereksiz. */
static double yari_alan(Kutu kutu)
{
    const Vec3 boy = vec3_cikar(kutu.en_cok, kutu.en_az);
    return boy.x * boy.y + boy.y * boy.z + boy.z * boy.x;
}

static double eksende(Vec3 v, int eksen)
{
    return eksen == 0 ? v.x : eksen == 1 ? v.y : v.z;
}

static double merkez(const Ucgen *u, int eksen)
{
    return (eksende(u->a, eksen) + eksende(u->b, eksen) + eksende(u->c, eksen)) / 3.0;
}

/* Merkezler, seçilen eksende eşit aralıklı kovalara dağıtılır; bölme son_kova'dan sonra. */
typedef struct {
    int eksen;
    double alt;
    double olcek;
    int son_kova;
} Bolme;

static int kova_no(const Bolme *bolme, const Ucgen *u)
{
    const int no = (int)((merkez(u, bolme->eksen) - bolme->alt) * bolme->olcek);
    /* Tam üst uçtaki merkez bir fazla kovaya düşer. */
    return no < KOVA_SAYISI ? no : KOVA_SAYISI - 1;
}

/* Yüzey alanı ölçütü (SAH): bir ışının kutuya girme olasılığı kutunun yüzey alanıyla
 * orantılıdır. Bölmenin beklenen maliyeti bu yüzden iki taraf için "alan * üçgen
 * sayısı" toplamıdır. Üçgenleri ortadan ikiye bölmek boşlukları görmezdi: tek bir
 * uzak üçgen koca bir kutuyu büyük ölçüde boş bırakabilir.
 *
 * Bütün üçgen sınırları yerine kova sınırları deneniyor: sıralama gerekmez, süre
 * üçgen sayısıyla doğrusal artar. Bölünecek yer yoksa false döner. */
static bool bolme_sec(const Ucgen *ucgenler, size_t sayi, Bolme *secilen, double *en_ucuz)
{
    bool bulundu = false;
    *en_ucuz = (double)INFINITY;

    for (int eksen = 0; eksen < 3; ++eksen) {
        double alt = (double)INFINITY;
        double ust = -(double)INFINITY;
        for (size_t i = 0; i < sayi; ++i) {
            const double m = merkez(&ucgenler[i], eksen);
            alt = kucuk(alt, m);
            ust = buyuk(ust, m);
        }
        Bolme aday = {.eksen = eksen, .alt = alt, .olcek = KOVA_SAYISI / (ust - alt)};
        /* Merkezler üst üsteyse ölçek sonsuz çıkar; bu eksende ayrılamazlar. */
        if (!(aday.olcek <= DBL_MAX)) {
            continue;
        }

        Kutu kutular[KOVA_SAYISI];
        size_t adetler[KOVA_SAYISI] = {0};
        for (int k = 0; k < KOVA_SAYISI; ++k) {
            kutular[k] = bos_kutu();
        }
        for (size_t i = 0; i < sayi; ++i) {
            const int k = kova_no(&aday, &ucgenler[i]);
            kutular[k] = birlestir(kutular[k], ucgen_kutusu(&ucgenler[i]));
            ++adetler[k];
        }

        /* sag[k]: k ve sonrasındaki kovaların maliyeti. Bir kez sağdan, bir kez soldan
         * geçince her sınırın maliyeti kutular yeniden toplanmadan bulunur. */
        double sag[KOVA_SAYISI];
        Kutu kutu = bos_kutu();
        size_t adet = 0;
        for (int k = KOVA_SAYISI - 1; k > 0; --k) {
            kutu = birlestir(kutu, kutular[k]);
            adet += adetler[k];
            sag[k] = adet > 0 ? yari_alan(kutu) * (double)adet : (double)INFINITY;
        }
        kutu = bos_kutu();
        adet = 0;
        for (int k = 0; k < KOVA_SAYISI - 1; ++k) {
            kutu = birlestir(kutu, kutular[k]);
            adet += adetler[k];
            const double maliyet = adet > 0 ? yari_alan(kutu) * (double)adet + sag[k + 1]
                                            : (double)INFINITY;
            if (maliyet < *en_ucuz) {
                *en_ucuz = maliyet;
                *secilen = aday;
                secilen->son_kova = k;
                bulundu = true;
            }
        }
    }
    return bulundu;
}

/* Bölmenin solunda kalanları başa toplar ve sayılarını döndürür. */
static size_t ayir(Ucgen *ucgenler, size_t sayi, const Bolme *bolme)
{
    size_t sol = 0;
    size_t sag = sayi;
    while (sol < sag) {
        if (kova_no(bolme, &ucgenler[sol]) <= bolme->son_kova) {
            ++sol;
        } else {
            --sag;
            const Ucgen gecici = ucgenler[sol];
            ucgenler[sol] = ucgenler[sag];
            ucgenler[sag] = gecici;
        }
    }
    return sol;
}

static void dugum_kur(Bvh *bvh, Ucgen *ucgenler, double pay, size_t no, size_t ilk, size_t sayi,
                      int derinlik)
{
    Kutu kutu = bos_kutu();
    for (size_t i = ilk; i < ilk + sayi; ++i) {
        kutu = birlestir(kutu, ucgen_kutusu(&ucgenler[i]));
    }
    const Vec3 paylar = vec3(pay, pay, pay);
    BvhDugum *dugum = &bvh->dugumler[no];
    dugum->kutu = (Kutu){vec3_cikar(kutu.en_az, paylar), vec3_topla(kutu.en_cok, paylar)};
    dugum->ilk = ilk;
    dugum->sayi = sayi;

    /* Yaprak olarak bırakmanın maliyeti üçgen sayısı kadardır. Çok derindeki düğüm ise
     * maliyetine bakılmadan yaprak kalır: sonuç yine doğru, yalnızca daha yavaş. */
    Bolme bolme;
    double maliyet;
    if (derinlik == BVH_EN_DERIN || !bolme_sec(ucgenler + ilk, sayi, &bolme, &maliyet) ||
        KUTU_MALIYETI + maliyet / yari_alan(kutu) >= (double)sayi) {
        return;
    }

    const size_t sol_sayi = ayir(ucgenler + ilk, sayi, &bolme);
    const size_t cocuk = bvh->dugum_sayisi;
    bvh->dugum_sayisi += 2;
    dugum->ilk = cocuk;
    dugum->sayi = 0;
    dugum_kur(bvh, ucgenler, pay, cocuk, ilk, sol_sayi, derinlik + 1);
    dugum_kur(bvh, ucgenler, pay, cocuk + 1, ilk + sol_sayi, sayi - sol_sayi, derinlik + 1);
}

bool bvh_kur(Bvh *bvh, Ucgen *ucgenler, size_t sayi)
{
    assert(sayi > 0);
    *bvh = (Bvh){0};

    /* Her bölme iki boş olmayan parça verir: n yapraklı ağaçta en çok 2n - 1 düğüm olur.
     * Yer baştan ayrılınca kurulum ortasında bellek hatası olasılığı kalmaz. */
    if (sayi > SIZE_MAX / 2 / sizeof *bvh->dugumler) {
        return false;
    }
    bvh->dugumler = malloc((2 * sayi - 1) * sizeof *bvh->dugumler);
    if (bvh->dugumler == NULL) {
        return false;
    }
    bvh->dugum_sayisi = 1;
    bvh->ucgenler = ucgenler;

    double en_buyuk = 0.0;
    for (size_t i = 0; i < sayi; ++i) {
        const Kutu kutu = ucgen_kutusu(&ucgenler[i]);
        for (int eksen = 0; eksen < 3; ++eksen) {
            en_buyuk = buyuk(en_buyuk, fabs(eksende(kutu.en_az, eksen)));
            en_buyuk = buyuk(en_buyuk, fabs(eksende(kutu.en_cok, eksen)));
        }
    }
    dugum_kur(bvh, ucgenler, KUTU_PAYI * en_buyuk, 0, 0, sayi, 0);
    return true;
}

void bvh_birak(Bvh *bvh)
{
    free(bvh->dugumler);
    *bvh = (Bvh){0};
}

/* Kutu, her eksende iki paralel düzlemin arasıdır. Işının üç aralıkta birden bulunduğu
 * bir parça varsa kutudan geçiyordur. *giris o parçanın başı.
 *
 * ters = 1 / yön. Yön bileşeni 0 ise sonsuz olur; ışın o eksende aralığın içindeyse
 * sınırlar eksi ve artı sonsuza gider ve eksen hiçbir şeyi kısıtlamaz. */
static inline bool kutu_kesis(const Kutu *kutu, Vec3 kaynak, Vec3 ters, double t_min, double t_max,
                              double *giris)
{
    const double x1 = (kutu->en_az.x - kaynak.x) * ters.x;
    const double x2 = (kutu->en_cok.x - kaynak.x) * ters.x;
    const double y1 = (kutu->en_az.y - kaynak.y) * ters.y;
    const double y2 = (kutu->en_cok.y - kaynak.y) * ters.y;
    const double z1 = (kutu->en_az.z - kaynak.z) * ters.z;
    const double z2 = (kutu->en_cok.z - kaynak.z) * ters.z;
    const double yakin = buyuk(buyuk(kucuk(x1, x2), kucuk(y1, y2)), buyuk(kucuk(z1, z2), t_min));
    const double uzak = kucuk(kucuk(buyuk(x1, x2), buyuk(y1, y2)), kucuk(buyuk(z1, z2), t_max));
    *giris = yakin;
    return yakin <= uzak;
}

/* Özyineleme yerine elde tutulan bir yığın: ışın başına çalıştığı için çağrı masrafı
 * önemli, boyu da BVH_EN_DERIN ile sınırlı. */
static const Ucgen *dolas(const Bvh *bvh, Isin isin, double t_min, double t_max, bool ilki_yeter,
                          double *t)
{
    struct {
        const BvhDugum *dugum;
        double giris;
    } bekleyenler[BVH_EN_DERIN];
    int bekleyen = 0;

    const Vec3 ters = vec3(1.0 / isin.yon.x, 1.0 / isin.yon.y, 1.0 / isin.yon.z);
    const Ucgen *bulunan = NULL;
    double en_yakin = t_max;
    double giris;
    const BvhDugum *dugum = bvh->dugumler;
    if (!kutu_kesis(&dugum->kutu, isin.kaynak, ters, t_min, en_yakin, &giris)) {
        return NULL;
    }

    for (;;) {
        if (dugum->sayi == 0) {
            const BvhDugum *yakin = &bvh->dugumler[dugum->ilk];
            const BvhDugum *uzak = yakin + 1;
            double yakin_giris;
            double uzak_giris;
            const bool yakin_var =
                kutu_kesis(&yakin->kutu, isin.kaynak, ters, t_min, en_yakin, &yakin_giris);
            const bool uzak_var =
                kutu_kesis(&uzak->kutu, isin.kaynak, ters, t_min, en_yakin, &uzak_giris);
            if (yakin_var && uzak_var) {
                /* Önce yakın kutu: orada bir üçgen bulunursa uzaktakine çoğu zaman hiç
                 * bakılmaz. */
                if (uzak_giris < yakin_giris) {
                    const BvhDugum *gecici = yakin;
                    yakin = uzak;
                    uzak = gecici;
                    uzak_giris = yakin_giris;
                }
                bekleyenler[bekleyen].dugum = uzak;
                bekleyenler[bekleyen].giris = uzak_giris;
                ++bekleyen;
                dugum = yakin;
                continue;
            }
            if (yakin_var || uzak_var) {
                dugum = yakin_var ? yakin : uzak;
                continue;
            }
        } else {
            const Ucgen *ucgenler = &bvh->ucgenler[dugum->ilk];
            for (size_t i = 0; i < dugum->sayi; ++i) {
                if (ucgen_kesis(&ucgenler[i], isin, t_min, en_yakin, &en_yakin)) {
                    bulunan = &ucgenler[i];
                    if (ilki_yeter) {
                        *t = en_yakin;
                        return bulunan;
                    }
                }
            }
        }

        /* Beklemeye alındıktan sonra daha yakın bir üçgen bulunduysa kutu atlanır. */
        do {
            if (bekleyen == 0) {
                if (bulunan != NULL) {
                    *t = en_yakin;
                }
                return bulunan;
            }
            --bekleyen;
        } while (bekleyenler[bekleyen].giris >= en_yakin);
        dugum = bekleyenler[bekleyen].dugum;
    }
}

const Ucgen *bvh_kesis(const Bvh *bvh, Isin isin, double t_min, double t_max, double *t)
{
    return dolas(bvh, isin, t_min, t_max, false, t);
}

bool bvh_engel_var(const Bvh *bvh, Isin isin, double t_min, double t_max)
{
    double t;
    return dolas(bvh, isin, t_min, t_max, true, &t) != NULL;
}
