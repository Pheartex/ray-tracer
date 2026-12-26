#include "kontrol.h"
#include "obj.h"
#include "rng.h"

#include <string.h>

#define GECICI_YOL "build/test_obj_gecici.obj"
#define KARE "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\n"

static ObjSonuc coz(const char *metin, ObjModel *model)
{
    return obj_coz(metin, strlen(metin), model);
}

static bool nokta_mi(Vec3 v, double x, double y, double z)
{
    return v.x == x && v.y == y && v.z == z;
}

static bool ucgen_mi(const Ucgen *u, Vec3 a, Vec3 b, Vec3 c)
{
    return nokta_mi(u->a, a.x, a.y, a.z) && nokta_mi(u->b, b.x, b.y, b.z) &&
           nokta_mi(u->c, c.x, c.y, c.z);
}

static const Vec3 P1 = {0.0, 0.0, 0.0};
static const Vec3 P2 = {1.0, 0.0, 0.0};
static const Vec3 P3 = {1.0, 1.0, 0.0};
static const Vec3 P4 = {0.0, 1.0, 0.0};

/* Hepsi aynı kareyi iki üçgen olarak vermeli. */
static void gecerli_yazimlar(Kontrol *k)
{
    const char *const metinler[] = {
        KARE "f 1 2 3 4\n",
        KARE "f 1 2 3\nf 1 3 4",
        KARE "f 1/1 2/2 3/3 4/4\n",
        KARE "f 1/1/1 2/2/1 3/3/1 4/4/1\n",
        KARE "f 1//1 2//1 3//1 4//1\n",
        KARE "f -4 -3 -2 -1\n",
        KARE "f 1 -3 3 -1 # yorum 9 9\n",
        KARE "  f\t1  2\t3 4  \n",
        "v 0 0 0\r\nv 1 0 0\r\nv 1 1 0\r\nv 0 1 0\r\nf 1 2 3 4\r\n",
        "\xEF\xBB\xBFv 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n",
        "v 0 0 0 1\nv 1.0 0 0 0.5 0.5 0.5\nv 1e0 +1 -0\nv .0 10e-1 0.\nf 1 2 3 4\n",
        "# baslik\nmtllib a.mtl\no kare\n" KARE "vt 5 5\nvn 0 0 1\ns off\nusemtl x\n\ng y\n"
        "f 1/1/1 2/1/1 3/1/1 4/1/1\n",
        /* Eksi indis o ana kadar okunan köşelerin sonundan sayılır. */
        "v 0 0 0\nv 1 0 0\nv 1 1 0\nf -3 -2 -1\nv 0 1 0\nf -4 -2 -1\n",
    };
    for (size_t i = 0; i < sizeof metinler / sizeof metinler[0]; ++i) {
        ObjModel model;
        const ObjSonuc sonuc = coz(metinler[i], &model);
        const bool dogru = sonuc.kod == OBJ_TAMAM && sonuc.satir == 0 && model.ucgen_sayisi == 2 &&
                           ucgen_mi(&model.ucgenler[0], P1, P2, P3) &&
                           ucgen_mi(&model.ucgenler[1], P1, P3, P4) &&
                           nokta_mi(model.ucgenler[0].normal, 0.0, 0.0, 1.0);
        if (!dogru) {
            printf("  gecerli metin %d\n", (int)i);
        }
        KONTROL(k, dogru);
        obj_birak(&model);
    }
}

static void bozuk_dosyalar(Kontrol *k)
{
    const struct {
        const char *metin;
        ObjKod kod;
        size_t satir;
    } durumlar[] = {
        {"", OBJ_BOS, 0},
        {"\n\n# yalnizca yorum\n", OBJ_BOS, 0},
        {KARE, OBJ_BOS, 0},
        {"bu bir model degil\n", OBJ_BOS, 0},
        /* Bütün yüzeylerin alanı sıfır: çizilecek bir şey yok. */
        {KARE "f 1 1 2\nf 3 3 3\n", OBJ_BOS, 0},

        {"v 1 2\nv 3 4 5\n", OBJ_BOZUK_SAYI, 1},
        {"v 1 2 # 3\n", OBJ_BOZUK_SAYI, 1},
        {"v\n", OBJ_BOZUK_SAYI, 1},
        {"v 0 0 0\nv 1 2", OBJ_BOZUK_SAYI, 2},
        {"v 1 2 \v\n3 4 5\n", OBJ_BOZUK_SAYI, 1},
        {"v 1 iki 3\n", OBJ_BOZUK_SAYI, 1},
        {"v 1.5abc 2 3\n", OBJ_BOZUK_SAYI, 1},
        {"v 1,5 2,5 3,5\n", OBJ_BOZUK_SAYI, 1},
        {"v 1 2 3,5\n", OBJ_BOZUK_SAYI, 1},
        {"v 1-2 3 4\n", OBJ_BOZUK_SAYI, 1},
        {"v nan 0 0\n", OBJ_BOZUK_SAYI, 1},
        {"v 0 inf 0\n", OBJ_BOZUK_SAYI, 1},
        {"v 0 0 -inf\n", OBJ_BOZUK_SAYI, 1},
        {"v 1e999 0 0\n", OBJ_BOZUK_SAYI, 1},
        {"v 0 -1e31 0\n", OBJ_BOZUK_SAYI, 1},

        {KARE "f 0 1 2\n", OBJ_BOZUK_INDIS, 5},
        {KARE "f 1 2 5\n", OBJ_BOZUK_INDIS, 5},
        {KARE "f 1 2 -5\n", OBJ_BOZUK_INDIS, 5},
        {KARE "\nf 1 2 3\nf 1 2 x\n", OBJ_BOZUK_INDIS, 7},
        {KARE "f 1 2 3.5\n", OBJ_BOZUK_INDIS, 5},
        {KARE "f /1 /2 /3\n", OBJ_BOZUK_INDIS, 5},
        {KARE "f 1 2 3 \\\n4\n", OBJ_BOZUK_INDIS, 5},
        {KARE "f 1 2 \v\n3\n", OBJ_BOZUK_INDIS, 5},
        {KARE "f 1 2 99999999999999999999999\n", OBJ_BOZUK_INDIS, 5},
        {KARE "f 1 2 -99999999999999999999999\n", OBJ_BOZUK_INDIS, 5},
        /* 2^32 + 1: indis 32 bite kırpılsaydı geçerli görünürdü. */
        {KARE "f 1 2 4294967297\n", OBJ_BOZUK_INDIS, 5},
        /* Yüzey kendinden sonra gelen köşeyi gösteriyor. */
        {"v 0 0 0\nv 1 0 0\nf 1 2 3\nv 0 1 0\n", OBJ_BOZUK_INDIS, 3},
        {"f 1 2 3\n", OBJ_BOZUK_INDIS, 1},

        {KARE "f\n", OBJ_EKSIK_YUZEY, 5},
        {KARE "f 1 2\n3\n", OBJ_EKSIK_YUZEY, 5},
        {KARE "f 1 2 3\nf 1", OBJ_EKSIK_YUZEY, 6},
    };
    for (size_t i = 0; i < sizeof durumlar / sizeof durumlar[0]; ++i) {
        ObjModel model = {.ucgen_sayisi = 77};
        const ObjSonuc sonuc = coz(durumlar[i].metin, &model);
        if (sonuc.kod != durumlar[i].kod || sonuc.satir != durumlar[i].satir) {
            printf("  bozuk metin %d: %s, satir %d\n", (int)i, obj_kod_metni(sonuc.kod),
                   (int)sonuc.satir);
        }
        KONTROL(k, sonuc.kod == durumlar[i].kod);
        KONTROL(k, sonuc.satir == durumlar[i].satir);
        KONTROL(k, model.ucgenler == NULL && model.ucgen_sayisi == 0);
        obj_birak(&model);
    }

    /* Dosyanın sonu sıfır baytlarıyla dolmuş: öncesi geçerli olsa da reddedilmeli. */
    static const char yarim[] = KARE "f 1 2 3 4\n\0\0\0\0";
    ObjModel model;
    const ObjSonuc sonuc = obj_coz(yarim, sizeof yarim - 1, &model);
    KONTROL(k, sonuc.kod == OBJ_NUL_BAYTI && sonuc.satir == 6);
    KONTROL(k, model.ucgenler == NULL);
}

static void cokgen(Kontrol *k)
{
    /* Düzgün altıgen: 4 üçgen, hepsi aynı yöne bakar ve alanları altıgeninkini verir. */
    char metin[512];
    int uzunluk = 0;
    for (int i = 0; i < 6; ++i) {
        const double aci = PI / 3.0 * i;
        uzunluk += snprintf(metin + uzunluk, sizeof metin - (size_t)uzunluk, "v %.17g 2 %.17g\n",
                            cos(aci), -sin(aci));
    }
    snprintf(metin + uzunluk, sizeof metin - (size_t)uzunluk, "f 1 2 3 4 5 6\n");
    ObjModel model;
    KONTROL(k, coz(metin, &model).kod == OBJ_TAMAM);
    KONTROL(k, model.ucgen_sayisi == 4);
    double alan = 0.0;
    for (size_t i = 0; i < model.ucgen_sayisi; ++i) {
        const Ucgen *u = &model.ucgenler[i];
        KONTROL_YAKIN(k, u->normal.y, 1.0, 1e-12);
        alan += 0.5 * vec3_uzunluk(vec3_capraz(vec3_cikar(u->b, u->a), vec3_cikar(u->c, u->a)));
    }
    KONTROL_YAKIN(k, alan, 1.5 * sqrt(3.0), 1e-12);

    obj_yerlestir(&model, 2.0, vec3(10.0, -1.0, 5.0));
    KONTROL(k, nokta_mi(model.ucgenler[0].a, 12.0, 3.0, 5.0));
    KONTROL_YAKIN(k, model.ucgenler[3].b.x, 9.0, 1e-12);
    KONTROL_YAKIN(k, model.ucgenler[3].c.z, 5.0 + sqrt(3.0), 1e-12);
    KONTROL_YAKIN(k, model.ucgenler[0].normal.y, 1.0, 1e-12);

    obj_birak(&model);
    KONTROL(k, model.ucgenler == NULL && model.ucgen_sayisi == 0);
    obj_birak(&model);
}

static bool dosya_yaz(const char *icerik, size_t boyut)
{
    FILE *dosya = fopen(GECICI_YOL, "wb");
    if (dosya == NULL) {
        return false;
    }
    const bool tamam = fwrite(icerik, 1, boyut, dosya) == boyut;
    return fclose(dosya) == 0 && tamam;
}

static void dosyadan(Kontrol *k)
{
    ObjModel model;
    KONTROL(k, obj_oku("build/boyle_bir_dosya_yok.obj", &model).kod == OBJ_ACILAMADI);
    KONTROL(k, model.ucgenler == NULL);

    KONTROL(k, dosya_yaz("", 0));
    KONTROL(k, obj_oku(GECICI_YOL, &model).kod == OBJ_BOS);
    KONTROL(k, dosya_yaz("\0\0\0\0", 4));
    KONTROL(k, obj_oku(GECICI_YOL, &model).kod == OBJ_NUL_BAYTI);

    /* Okuma arabelleği ve diziler defalarca büyümeli: ızgara biçiminde bir yüzey. */
    enum { KENAR = 60 };
    FILE *dosya = fopen(GECICI_YOL, "wb");
    KONTROL(k, dosya != NULL);
    if (dosya == NULL) {
        return;
    }
    for (int i = 0; i <= KENAR; ++i) {
        for (int j = 0; j <= KENAR; ++j) {
            fprintf(dosya, "v %d %d %d\n", j, i, i * j);
        }
    }
    for (int i = 0; i < KENAR; ++i) {
        for (int j = 0; j < KENAR; ++j) {
            const int n = i * (KENAR + 1) + j + 1;
            fprintf(dosya, "f %d %d %d %d\n", n, n + 1, n + KENAR + 2, n + KENAR + 1);
        }
    }
    KONTROL(k, fclose(dosya) == 0);

    KONTROL(k, obj_oku(GECICI_YOL, &model).kod == OBJ_TAMAM);
    KONTROL(k, model.ucgen_sayisi == 2 * KENAR * KENAR);
    int yanlis = 0;
    for (int n = 0; n < (int)model.ucgen_sayisi; ++n) {
        const double x = n / 2 % KENAR;
        const double y = n / 2 / KENAR;
        const Ucgen *u = &model.ucgenler[n];
        const Vec3 karsi = n % 2 == 0 ? u->c : u->b;
        yanlis += !nokta_mi(u->a, x, y, x * y) ||
                  !nokta_mi(karsi, x + 1.0, y + 1.0, (x + 1.0) * (y + 1.0));
    }
    KONTROL(k, yanlis == 0);
    obj_birak(&model);
    remove(GECICI_YOL);
}

/* Geçerli bir metnin baytları rastgele bozulur. Sonucun ne olduğu önemli değil:
 * program çökmemeli, "tamam" dediği modelde kullanılamaz üçgen bulunmamalı. */
static void rastgele_bozma(Kontrol *k)
{
    static const char saglam[] = "# m\n" KARE "vn 0 0 1\nf 1//1 2//1 3//1 4//1\nf -1 -2 -3\n";
    static const char parcalar[] = "0123456789+-./\\#\n\r\t vfeEnaix\v\0\xFF";
    enum { ADET = 50000 };
    Rng rng = rng_kur(12);
    int tamam = 0;
    int hatali = 0;
    int kullanilamaz = 0;
    for (int i = 0; i < ADET; ++i) {
        char metin[sizeof saglam];
        memcpy(metin, saglam, sizeof saglam);
        /* Kısaltma, yarım kalmış dosyayı da dener. */
        const size_t tam = sizeof saglam - 1;
        const size_t boyut = i % 4 == 0 ? (size_t)(rng_u64(&rng) % sizeof saglam) : tam;
        const int bozulan = 1 + (int)(rng_u64(&rng) % 4);
        for (int b = 0; b < bozulan; ++b) {
            const size_t yer = (size_t)(rng_u64(&rng) % (sizeof saglam - 1));
            metin[yer] = parcalar[rng_u64(&rng) % (sizeof parcalar - 1)];
        }
        metin[boyut] = '\0';

        ObjModel model;
        const ObjSonuc sonuc = obj_coz(metin, boyut, &model);
        if (sonuc.kod != OBJ_TAMAM) {
            ++hatali;
            kullanilamaz += model.ucgenler != NULL || model.ucgen_sayisi != 0;
        } else {
            ++tamam;
            kullanilamaz += model.ucgen_sayisi == 0;
            for (size_t u = 0; u < model.ucgen_sayisi; ++u) {
                kullanilamaz += !(fabs(vec3_uzunluk(model.ucgenler[u].normal) - 1.0) < 1e-12);
            }
        }
        obj_birak(&model);
    }
    KONTROL(k, kullanilamaz == 0);
    /* İki sonuç da sık görülmeli; yoksa bozma işlemi bir şey denemiyor demektir. */
    KONTROL(k, tamam > ADET / 20);
    KONTROL(k, hatali > ADET / 20);
}

int main(void)
{
    Kontrol k = {0};
    gecerli_yazimlar(&k);
    bozuk_dosyalar(&k);
    cokgen(&k);
    dosyadan(&k);
    rastgele_bozma(&k);
    return kontrol_bitir(&k, "obj");
}
