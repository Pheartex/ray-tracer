#include "domino.h"
#include "kontrol.h"

/* Taşın merkezi ve merkezden yüzlere giden üç vektörü. */
typedef struct {
    Vec3 merkez;
    Vec3 yari[3];
} Kutucuk;

static Kutucuk kutucuk(const DominoTasi *tas)
{
    return (Kutucuk){
        domino_noktasi(tas, vec3(-DOMINO_KALINLIK / 2.0, DOMINO_BOY / 2.0, 0.0)),
        {vec3_cikar(domino_noktasi(tas, vec3(DOMINO_KALINLIK / 2.0, 0.0, 0.0)), tas->yer),
         vec3_cikar(domino_noktasi(tas, vec3(0.0, DOMINO_BOY / 2.0, 0.0)), tas->yer),
         vec3_cikar(domino_noktasi(tas, vec3(0.0, 0.0, DOMINO_EN / 2.0)), tas->yer)}};
}

static double izdusum(const Kutucuk *k, Vec3 eksen)
{
    return fabs(vec3_nokta(k->yari[0], eksen)) + fabs(vec3_nokta(k->yari[1], eksen)) +
           fabs(vec3_nokta(k->yari[2], eksen));
}

/* Ayıran eksen teoremi: iki kutu, 15 eksenin birinde ayrılabiliyorsa kesişmez. Sonuç en
 * iyi eksendeki aralık; eksiyse kutular o kadar iç içe. Taşların yerini bulan kod tek bir
 * yüzle köşeye bakıyor, burası ise kutuların tamamına. */
static double aralik(const Kutucuk *a, const Kutucuk *b)
{
    const Vec3 fark = vec3_cikar(b->merkez, a->merkez);
    double en_iyi = -1e9;
    for (int i = 0; i < 15; ++i) {
        const Vec3 eksen = i < 3   ? a->yari[i]
                           : i < 6 ? b->yari[i - 3]
                                   : vec3_capraz(a->yari[(i - 6) / 3], b->yari[(i - 6) % 3]);
        const double boy = vec3_uzunluk(eksen);
        if (boy > 1e-9) {
            const Vec3 birim = vec3_olcekle(eksen, 1.0 / boy);
            en_iyi = fmax(en_iyi, fabs(vec3_nokta(fark, birim)) - izdusum(a, birim) -
                                      izdusum(b, birim));
        }
    }
    return en_iyi;
}

static void dizilim(Kontrol *k, const DominoTasi *taslar, int sayi, int cephe)
{
    KONTROL(k, sayi > 250 && sayi < DOMINO_EN_COK);
    KONTROL(k, cephe > 40 && cephe < sayi - 100);

    /* Ayaktakiler dimdik, devrilenler geriye doğru gittikçe daha yatık. */
    int egri_duran = 0;
    int sirasiz = 0;
    for (int i = 0; i < sayi; ++i) {
        if (i >= cephe) {
            egri_duran += taslar[i].egim != 0.0;
        } else {
            sirasiz += !(taslar[i].egim > taslar[i + 1].egim - 0.01);
        }
    }
    KONTROL(k, egri_duran == 0);
    KONTROL(k, sirasiz == 0);
    KONTROL(k, taslar[cephe - 1].egim > 0.15 && taslar[cephe - 1].egim < 0.35);
    /* Uzun dizide eğimin varacağı sınır: aralık * cos(eğim) = kalınlık, yani 68.8 derece.
     * Sarmalın iç kenarı biraz daha sık olduğu için gerçek değer az altında. */
    KONTROL_YAKIN(k, taslar[0].egim * 180.0 / PI, 68.0, 1.5);
}

static void temas(Kontrol *k, const DominoTasi *taslar, int sayi, int cephe)
{
    double en_derin = 0.0;
    double en_uzak_temas = 0.0;
    double en_uzak_bas = 0.0;
    double en_alcak = 0.0;
    double kureye = 1e9;
    for (int i = 0; i < sayi; ++i) {
        const Kutucuk a = kutucuk(&taslar[i]);
        for (int j = i + 1; j < sayi; ++j) {
            const Kutucuk b = kutucuk(&taslar[j]);
            const double bosluk = aralik(&a, &b);
            en_derin = fmin(en_derin, bosluk);
            if (j == i + 1 && i < cephe) {
                en_uzak_temas = fmax(en_uzak_temas, bosluk);
                if (i >= cephe - 10) {
                    en_uzak_bas = fmax(en_uzak_bas, bosluk);
                }
            }
        }
        const double alt = a.merkez.y - izdusum(&a, vec3(0.0, 1.0, 0.0));
        en_alcak = fmin(en_alcak, alt);

        /* Kürenin merkezine kutunun en yakın noktası. */
        const Vec3 kure = vec3(0.0, 0.75, -5.0);
        Vec3 yakin = a.merkez;
        for (int e = 0; e < 3; ++e) {
            const double boy_kare = vec3_uzunluk_kare(a.yari[e]);
            const double pay = vec3_nokta(vec3_cikar(kure, a.merkez), a.yari[e]) / boy_kare;
            yakin = vec3_topla(yakin, vec3_olcekle(a.yari[e], fmax(fmin(pay, 1.0), -1.0)));
        }
        kureye = fmin(kureye, vec3_uzunluk(vec3_cikar(yakin, kure)));
    }
    /* Hiçbir iki taş iç içe değil, devrilenler sonrakine gerçekten değiyor, kimse zemine
     * batmıyor ve kimse küreye girmiyor. */
    KONTROL(k, en_derin > -1e-9);
    KONTROL(k, en_uzak_bas < 1e-9);
    /* Dalganın arkasında neredeyse yüz yüze yatan taşlarda iki kenar çapraz değiyor;
     * köşelere bakan hesap orada taş boyunun beş binde biri kadar pay bırakıyor. */
    KONTROL(k, en_uzak_temas < 2e-4);
    KONTROL(k, en_alcak > -1e-9);
    KONTROL(k, kureye > 0.80);
}

static void sahne(Kontrol *k, int sayi)
{
    Dekor dekor;
    KONTROL(k, domino_kur(&dekor));
    size_t ucgen = 0;
    for (int i = 0; i < dekor.parca_sayisi; ++i) {
        KONTROL(k, dekor.parcalar[i].sayi > 0);
        const Vec3 renk = dekor.malzemeler[i].renk;
        KONTROL(k, fmin(renk.x, fmin(renk.y, renk.z)) > 0.0);
        KONTROL(k, fmax(renk.x, fmax(renk.y, renk.z)) < 1.0);
        ucgen += dekor.parcalar[i].sayi;
    }
    KONTROL(k, ucgen == (size_t)sayi * 12);
    KONTROL(k, dekor.sahne.kure_sayisi == 1);
    dekor_birak(&dekor);
    KONTROL(k, dekor.parca_sayisi == 0 && dekor.parcalar[0].ucgenler == NULL);
    dekor_birak(&dekor);
}

int main(void)
{
    Kontrol k = {0};
    static DominoTasi taslar[DOMINO_EN_COK];
    int cephe;
    const int sayi = domino_diz(taslar, &cephe);
    dizilim(&k, taslar, sayi, cephe);
    temas(&k, taslar, sayi, cephe);
    sahne(&k, sayi);
    return kontrol_bitir(&k, "domino");
}
