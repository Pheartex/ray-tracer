#include "yuzey.h"

#include "dizi.h"

#include <math.h>

void ucgen_dizisi_birak(UcgenDizisi *dizi)
{
    free(dizi->ucgenler);
    *dizi = (UcgenDizisi){0};
}

static void ucgen_ekle(UcgenDizisi *dizi, Vec3 a, Vec3 b, Vec3 c)
{
    Ucgen ucgen;
    if (dizi->bellek_yok || !ucgen_kur(&ucgen, a, b, c)) {
        return;
    }
    if (dizi->sayi == dizi->kapasite) {
        Ucgen *yeni = dizi_buyut(dizi->ucgenler, &dizi->kapasite, sizeof *yeni);
        if (yeni == NULL) {
            dizi->bellek_yok = true;
            return;
        }
        dizi->ucgenler = yeni;
    }
    dizi->ucgenler[dizi->sayi++] = ucgen;
}

static void dortgen_ekle(UcgenDizisi *dizi, Vec3 a, Vec3 b, Vec3 c, Vec3 d)
{
    ucgen_ekle(dizi, a, b, c);
    ucgen_ekle(dizi, a, c, d);
}

void yuzey_ekle(UcgenDizisi *dizi, YuzeyIslevi nokta, const void *sekil, YuzeyBolgesi bolge)
{
    for (int i = bolge.u_ilk; i < bolge.u_son; ++i) {
        const double u0 = (double)i / bolge.nu;
        const double u1 = (double)(i + 1) / bolge.nu;
        for (int j = bolge.v_ilk; j < bolge.v_son; ++j) {
            const double v0 = (double)j / bolge.nv;
            const double v1 = (double)(j + 1) / bolge.nv;
            dortgen_ekle(dizi, nokta(sekil, u0, v0), nokta(sekil, u1, v0), nokta(sekil, u1, v1),
                         nokta(sekil, u0, v1));
        }
    }
}

/* x, y, z sağ el sırasında verilirse normaller dışarı bakar. */
static void yan_yuzler_ekle(UcgenDizisi *dizi, Vec3 merkez, Vec3 x, Vec3 y, Vec3 z)
{
    const Vec3 koseler[] = {
        vec3_cikar(vec3_cikar(merkez, x), y),
        vec3_cikar(vec3_topla(merkez, x), y),
        vec3_topla(vec3_topla(merkez, x), y),
        vec3_topla(vec3_cikar(merkez, x), y),
    };
    for (int i = 0; i < 4; ++i) {
        const Vec3 a = koseler[i];
        const Vec3 b = koseler[(i + 1) % 4];
        dortgen_ekle(dizi, vec3_cikar(a, z), vec3_cikar(b, z), vec3_topla(b, z),
                     vec3_topla(a, z));
    }
}

void egik_kutu_ekle(UcgenDizisi *dizi, Vec3 merkez, Vec3 x, Vec3 y, Vec3 z)
{
    yan_yuzler_ekle(dizi, merkez, x, y, z);

    const Vec3 on = vec3_topla(merkez, z);
    const Vec3 arka = vec3_cikar(merkez, z);
    dortgen_ekle(dizi, vec3_cikar(vec3_cikar(on, x), y), vec3_cikar(vec3_topla(on, x), y),
                 vec3_topla(vec3_topla(on, x), y), vec3_topla(vec3_cikar(on, x), y));
    dortgen_ekle(dizi, vec3_cikar(vec3_cikar(arka, x), y), vec3_topla(vec3_cikar(arka, x), y),
                 vec3_topla(vec3_topla(arka, x), y), vec3_cikar(vec3_topla(arka, x), y));
}

void kutu_ekle(UcgenDizisi *dizi, Vec3 merkez, Vec3 yari_boy)
{
    egik_kutu_ekle(dizi, merkez, vec3(yari_boy.x, 0.0, 0.0), vec3(0.0, yari_boy.y, 0.0),
                   vec3(0.0, 0.0, yari_boy.z));
}

void cubuk_ekle(UcgenDizisi *dizi, Vec3 a, Vec3 b, double yari_kalinlik)
{
    const Vec3 yari = vec3_olcekle(vec3_cikar(b, a), 0.5);
    const Vec3 yon = vec3_normalize(yari);
    /* Yardımcı eksen çubuğa paralel olursa çarpım sıfır olur; bu yüzden çubuğun en az
     * uzandığı iki eksenden biri seçiliyor. */
    const Vec3 yardimci = fabs(yon.x) < 0.6 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
    const Vec3 x = vec3_normalize(vec3_capraz(yardimci, yon));
    const Vec3 y = vec3_capraz(yon, x);
    yan_yuzler_ekle(dizi, vec3_topla(a, yari), vec3_olcekle(x, yari_kalinlik),
                    vec3_olcekle(y, yari_kalinlik), yari);
}
