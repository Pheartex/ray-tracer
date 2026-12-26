#include "obj.h"

#include "dizi.h"

#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Kesişim hesabı koordinatları birbiriyle çarpar; dev bir sayı orada sonsuza taşar ve
 * üçgen sessizce kaybolurdu. Bu sınır her gerçek modelin çok üstünde. */
static const double EN_BUYUK_KOORDINAT = 1e30;

typedef struct {
    Vec3 *koseler;
    size_t kose_sayisi;
    size_t kose_kapasitesi;
    Ucgen *ucgenler;
    size_t ucgen_sayisi;
    size_t ucgen_kapasitesi;
} Okuyucu;

static bool kose_ekle(Okuyucu *o, Vec3 kose)
{
    if (o->kose_sayisi == o->kose_kapasitesi) {
        Vec3 *yeni = dizi_buyut(o->koseler, &o->kose_kapasitesi, sizeof *yeni);
        if (yeni == NULL) {
            return false;
        }
        o->koseler = yeni;
    }
    o->koseler[o->kose_sayisi++] = kose;
    return true;
}

static bool ucgen_ekle(Okuyucu *o, Ucgen ucgen)
{
    if (o->ucgen_sayisi == o->ucgen_kapasitesi) {
        Ucgen *yeni = dizi_buyut(o->ucgenler, &o->ucgen_kapasitesi, sizeof *yeni);
        if (yeni == NULL) {
            return false;
        }
        o->ucgenler = yeni;
    }
    o->ucgenler[o->ucgen_sayisi++] = ucgen;
    return true;
}

/* '\r' boşluk sayılıyor: Windows satır sonları ayrıca ele alınmak zorunda kalmıyor. */
static bool bosluk_mu(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

static bool satir_bitti(char c)
{
    return c == '\0' || c == '\n' || c == '#';
}

static bool ayrac_mi(char c)
{
    return bosluk_mu(c) || satir_bitti(c);
}

static const char *bosluk_atla(const char *p)
{
    while (bosluk_mu(*p)) {
        ++p;
    }
    return p;
}

/* strtod ve strtoll satır sonunu da boşluk sayıp geçer: "v 1 2" satırının eksik üçüncü
 * sayısı alttaki satırdan okunurdu. Boşlukları bu yüzden bosluk_atla geçiyor; geriye
 * kalan her boşluk karakteri burada hatadır. */
static bool sayi_baslar(const char *p)
{
    return !isspace((unsigned char)*p);
}

static bool sayi_al(const char **p, double *sayi)
{
    const char *bas = bosluk_atla(*p);
    if (!sayi_baslar(bas)) {
        return false;
    }
    /* Ondalık ayracı yerel ayara bağlıdır, ama program setlocale çağırmadıkça her
     * bilgisayarda noktadır. */
    char *son = NULL;
    const double deger = strtod(bas, &son);

    /* strtod "nan" ve "inf"i de sayı sayar; karşılaştırma ikisini de eler. */
    if (son == bas || !ayrac_mi(*son) || !(fabs(deger) <= EN_BUYUK_KOORDINAT)) {
        return false;
    }
    *p = son;
    *sayi = deger;
    return true;
}

/* "7", "7/2", "7/2/3" ve "7//3" biçimlerinden yalnızca köşeyi (7) alır. */
static bool indis_al(const char **p, size_t kose_sayisi, size_t *indis)
{
    const char *bas = bosluk_atla(*p);
    if (!sayi_baslar(bas)) {
        return false;
    }
    char *son = NULL;
    long long sira = strtoll(bas, &son, 10);
    if (son == bas || !(ayrac_mi(*son) || *son == '/')) {
        return false;
    }
    while (!ayrac_mi(*son)) {
        ++son;
    }

    /* OBJ 1'den sayar; eksi sayı sondan geriye doğrudur (-1 son okunan köşe). Taşan
     * sayıyı strtoll en uç değere çeker, o da aralık dışında kalır. */
    const long long adet = (long long)kose_sayisi;
    if (sira < 0) {
        sira += adet + 1;
    }
    if (sira < 1 || sira > adet) {
        return false;
    }
    *p = son;
    *indis = (size_t)(sira - 1);
    return true;
}

static ObjKod kose_oku(Okuyucu *o, const char *p)
{
    Vec3 kose;
    /* Satırda üçten çok sayı olabilir (w ya da köşe rengi); fazlasına bakılmıyor. */
    if (!sayi_al(&p, &kose.x) || !sayi_al(&p, &kose.y) || !sayi_al(&p, &kose.z)) {
        return OBJ_BOZUK_SAYI;
    }
    return kose_ekle(o, kose) ? OBJ_TAMAM : OBJ_BELLEK_YOK;
}

static ObjKod yuzey_oku(Okuyucu *o, const char *p)
{
    size_t ilk = 0;
    size_t onceki = 0;
    size_t adet = 0;
    for (p = bosluk_atla(p); !satir_bitti(*p); p = bosluk_atla(p)) {
        size_t simdiki = 0;
        if (!indis_al(&p, o->kose_sayisi, &simdiki)) {
            return OBJ_BOZUK_INDIS;
        }
        if (adet == 0) {
            ilk = simdiki;
        } else if (adet >= 2) {
            Ucgen ucgen;
            if (ucgen_kur(&ucgen, o->koseler[ilk], o->koseler[onceki], o->koseler[simdiki]) &&
                !ucgen_ekle(o, ucgen)) {
                return OBJ_BELLEK_YOK;
            }
        }
        onceki = simdiki;
        ++adet;
    }
    return adet >= 3 ? OBJ_TAMAM : OBJ_EKSIK_YUZEY;
}

static ObjKod satir_oku(Okuyucu *o, const char *p)
{
    p = bosluk_atla(p);
    /* İkinci karaktere de bakılıyor: "vt" ve "vn" köşe değildir. */
    if (p[0] == 'v' && ayrac_mi(p[1])) {
        return kose_oku(o, p + 1);
    }
    if (p[0] == 'f' && ayrac_mi(p[1])) {
        return yuzey_oku(o, p + 1);
    }
    return OBJ_TAMAM;
}

ObjSonuc obj_coz(const char *metin, size_t boyut, ObjModel *model)
{
    assert(metin[boyut] == '\0');
    *model = (ObjModel){0};

    Okuyucu o = {0};
    ObjSonuc sonuc = {.kod = OBJ_TAMAM, .satir = 1};
    const char *p = metin;

    /* Windows'ta bazı düzenleyiciler dosyanın başına görünmez bir UTF-8 işareti (BOM)
     * koyar. Atlanmazsa ilk satır tanınmaz; o satır bir köşeyse bütün indisler kayar. */
    if (strncmp(p, "\xEF\xBB\xBF", 3) == 0) {
        p += 3;
    }
    for (;;) {
        sonuc.kod = satir_oku(&o, p);
        p += strcspn(p, "\n");
        if (sonuc.kod != OBJ_TAMAM || *p == '\0') {
            break;
        }
        ++p;
        ++sonuc.satir;
    }

    /* Metin boyuttan önce bittiyse araya NUL karışmış: ikili ya da UTF-16 bir dosya, ya
     * da bilgisayar yazma sırasında kapandığı için sonu sıfırlarla dolmuş bir dosya. */
    if (sonuc.kod == OBJ_TAMAM && (size_t)(p - metin) != boyut) {
        sonuc.kod = OBJ_NUL_BAYTI;
    }
    if (sonuc.kod == OBJ_TAMAM) {
        sonuc = (ObjSonuc){.kod = o.ucgen_sayisi > 0 ? OBJ_TAMAM : OBJ_BOS, .satir = 0};
    }

    free(o.koseler);
    if (sonuc.kod != OBJ_TAMAM) {
        free(o.ucgenler);
        return sonuc;
    }
    *model = (ObjModel){.ucgenler = o.ucgenler, .ucgen_sayisi = o.ucgen_sayisi};
    return sonuc;
}

/* Dosyanın tamamını, sonuna NUL koyarak okur. Uzun satırlar için ayrı bir sınır
 * gerekmiyor; dosya boyunu önceden sormak da (ftell) 2 GB'ta takılırdı. */
static ObjKod dosya_oku(const char *yol, char **metin, size_t *boyut)
{
    FILE *dosya = fopen(yol, "rb");
    if (dosya == NULL) {
        return OBJ_ACILAMADI;
    }

    ObjKod kod = OBJ_TAMAM;
    char *veri = NULL;
    size_t kapasite = 0;
    size_t dolu = 0;
    for (;;) {
        /* Bir bayt hep NUL için boş kalmalı. */
        if (kapasite - dolu < 2) {
            char *yeni = dizi_buyut(veri, &kapasite, 1);
            if (yeni == NULL) {
                kod = OBJ_BELLEK_YOK;
                break;
            }
            veri = yeni;
        }
        const size_t okunan = fread(veri + dolu, 1, kapasite - dolu - 1, dosya);
        dolu += okunan;
        if (okunan == 0) {
            /* fread dosya sonu ile okuma hatasını ayırmaz. */
            kod = ferror(dosya) ? OBJ_OKUNAMADI : OBJ_TAMAM;
            break;
        }
    }
    fclose(dosya);

    if (kod != OBJ_TAMAM) {
        free(veri);
        return kod;
    }
    veri[dolu] = '\0';
    *metin = veri;
    *boyut = dolu;
    return OBJ_TAMAM;
}

ObjSonuc obj_oku(const char *yol, ObjModel *model)
{
    *model = (ObjModel){0};
    char *metin = NULL;
    size_t boyut = 0;
    const ObjKod kod = dosya_oku(yol, &metin, &boyut);
    if (kod != OBJ_TAMAM) {
        return (ObjSonuc){.kod = kod, .satir = 0};
    }
    const ObjSonuc sonuc = obj_coz(metin, boyut, model);
    free(metin);
    return sonuc;
}

void obj_yerlestir(ObjModel *model, double olcek, Vec3 konum)
{
    assert(olcek > 0.0);
    for (size_t i = 0; i < model->ucgen_sayisi; ++i) {
        Ucgen *u = &model->ucgenler[i];
        /* Her yönde aynı oranda büyütmek ve kaydırmak normalin yönünü değiştirmez. */
        u->a = vec3_topla(vec3_olcekle(u->a, olcek), konum);
        u->b = vec3_topla(vec3_olcekle(u->b, olcek), konum);
        u->c = vec3_topla(vec3_olcekle(u->c, olcek), konum);
    }
}

void obj_birak(ObjModel *model)
{
    free(model->ucgenler);
    *model = (ObjModel){0};
}

const char *obj_kod_metni(ObjKod kod)
{
    /* default yok: yeni bir hata kodu eklenip burada unutulursa -Wall uyarır. */
    switch (kod) {
    case OBJ_TAMAM:
        return "tamam";
    case OBJ_ACILAMADI:
        return "dosya acilamadi";
    case OBJ_OKUNAMADI:
        return "dosya okunurken hata olustu";
    case OBJ_BELLEK_YOK:
        return "bellek yetmedi";
    case OBJ_NUL_BAYTI:
        return "NUL bayti var, dosya metin degil ya da yazimi yarida kalmis";
    case OBJ_BOZUK_SAYI:
        return "kose koordinati eksik ya da gecersiz";
    case OBJ_BOZUK_INDIS:
        return "yuzey gecersiz ya da henuz tanimlanmamis bir koseyi gosteriyor";
    case OBJ_EKSIK_YUZEY:
        return "yuzeyin ucten az kosesi var";
    case OBJ_BOS:
        return "dosyada cizilecek yuzey yok";
    }
    return "bilinmeyen hata";
}
