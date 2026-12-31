/* Sitedeki 3B sahnelerin verisini üretir: build veri
 *
 * Site üç boyutlu gezilebildiği için görüntü yetmiyor; programın kendisinin bildiği şeyler
 * gerekiyor. build/ içine yazılanlar:
 *   veri_SAHNE.bin        daha az üçgenli geometri, köşe normalleri, köşelere gelen dolaylı ışık
 *   veri_sarnic-isin.bin  kameradan atılan ışınların ilk çarptığı noktalar, 1 ve 64 örnekli
 *                         renkleriyle; ayrıca gözden göğe bütün sekmeleriyle ışın yolları
 *   veri_kapadokya-agac.bin  tam geometrinin kutu ağacından ilk katlar ve bir ışının ağaçta
 *                         izlediği yol
 *   pano_SAHNE.bmp        sahnenin çepeçevre görüntüsü; kürelerin içinden sıradaki sahne görünsün
 * Işık hesabı src/ içindeki kodun aynısı (yol_rengi); burada yeni bir yöntem yok. */

#define sarnic_kur sarnic_kur_tam
#include "../src/sarnic.c"
#undef sarnic_kur
#undef ELEMAN
#define kapadokya_kur kapadokya_kur_tam
#define kapadokya_arazi arazi_yuksekligi
#include "../src/kapadokya.c"
#undef kapadokya_kur

#include "bmp.h"
#include "cizim.h"
#include "domino.h"
#include "renk.h"
#include "yol.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ELEMAN(dizi) (sizeof(dizi) / sizeof(dizi)[0])
enum { IS_PARCACIGI = 4, SEKME = 8, ISIK_ORNEGI = 256, NOKTA = 150000, NOKTA_ORNEGI = 64, YOL = 700,
       YOL_KOSE = 11, AGAC_KATI = 11 };

static void *ayir_ya_da_cik(size_t sayi, size_t boy)
{
    void *p = calloc(sayi, boy);
    if (p == NULL) {
        fputs("HATA: bellek yetmedi\n", stderr);
        exit(1);
    }
    return p;
}

/* --- Az üçgenli geometri: aynı formüller, daha seyrek ızgara --- */

/* Işık köşelerde saklanıyor. Programın gövdesinde uç halkalar kaidenin ve başlığın içinde
 * kalıyor; ışıkları sıfır olduğu için karanlık yarım metre yayılırdı. Görünen yüzün hemen
 * başladığı yere birer halka daha ekleniyor, biçim değişmiyor. */
static const Kesit GOVDE_SITE[] = {
    {0.3000, 0.55}, {0.3017, 0.606}, {0.3051, 0.72}, {0.312, 0.95}, {0.318, 1.45},  {0.316, 1.95},
    {0.308, 2.45},  {0.296, 2.95},   {0.2864, 3.25}, {0.2826, 3.37}, {0.2810, 3.42}, {0.280, 3.45},
};

static void sarnic_az(Dekor *d)
{
    for (int j = 0; j < DERINLIK; ++j) {
        const bool on = j < 5;
        for (int i = 0; i < SIRA; ++i) {
            const Vec3 yer = sutun_yeri(i, j);
            /* 20 yiv var: gövdenin çevresi 20'nin katı olmazsa yivler kayar. */
            torna_ekle(&d->parcalar[SARNIC_TAS], yer, GOVDE_SITE, ELEMAN(GOVDE_SITE), 0.07, on ? 80 : 40);
            torna_ekle(&d->parcalar[SARNIC_OYMA], yer, KAIDE, ELEMAN(KAIDE), 0.0, on ? 48 : 28);
            torna_ekle(&d->parcalar[SARNIC_OYMA], yer, BASLIK, ELEMAN(BASLIK), 0.0, on ? 48 : 28);
            if (j + 1 < DERINLIK) {
                kemer_ekle(d, yer, sutun_yeri(i, j + 1));
            }
            if (i + 1 < SIRA) {
                kemer_ekle(d, yer, sutun_yeri(i + 1, j));
            }
        }
    }
    d->parca_sayisi = SARNIC_PARCA;
}

static void kapadokya_az(Dekor *d)
{
    enum { DERIN = 170, EN = 340, CEVRE = 60, GOVDE_KAT = 46, SAPKA_KAT = 10 };
    yuzey_ekle(&d->parcalar[KAPADOKYA_ARAZI], arazi_noktasi, NULL,
               (YuzeyBolgesi){.nu = DERIN, .nv = EN, .u_son = DERIN, .v_son = EN});
    for (size_t i = 0; i < ELEMAN(BACALAR); ++i) {
        yuzey_ekle(&d->parcalar[KAPADOKYA_KAYA], govde_noktasi, &BACALAR[i],
                   (YuzeyBolgesi){.nu = GOVDE_KAT, .nv = CEVRE, .u_son = GOVDE_KAT, .v_son = CEVRE});
        yuzey_ekle(&d->parcalar[KAPADOKYA_SAPKA], sapka_noktasi, &BACALAR[i],
                   (YuzeyBolgesi){.nu = SAPKA_KAT, .nv = CEVRE, .u_son = SAPKA_KAT, .v_son = CEVRE});
    }
    for (int i = 0; i < KAPADOKYA_BALON; ++i) {
        balon_ekle(d, i);
    }
    d->parca_sayisi = KAPADOKYA_PARCA;
}

/* --- Köşeleri birleştirme --- */

typedef struct {
    int64_t x, y, z;
    int parca;
    uint32_t ucgen, kose;
} Kose;

typedef struct {
    Vec3 yer, normal;
    int parca;
} Dugum;

typedef struct {
    Dugum *dugumler;
    size_t dugum_sayisi;
    uint32_t *sira;
    size_t ucgen_sayisi;
} Orgu;

static int kose_sirala(const void *a, const void *b)
{
    const Kose *p = a;
    const Kose *q = b;
    if (p->x != q->x) return p->x < q->x ? -1 : 1;
    if (p->y != q->y) return p->y < q->y ? -1 : 1;
    if (p->z != q->z) return p->z < q->z ? -1 : 1;
    if (p->parca != q->parca) return p->parca - q->parca;
    if (p->ucgen != q->ucgen) return p->ucgen < q->ucgen ? -1 : 1;
    return (int)p->kose - (int)q->kose;
}

static Vec3 ucgen_kosesi(const Ucgen *u, uint32_t k)
{
    return k == 0 ? u->a : k == 1 ? u->b : u->c;
}

/* Aynı yerdeki köşeler tek köşe olur; aralarındaki açı 38 dereceyi aşan yüzler ise ayrı kalır
 * ki taşların kenarı keskin, sütunun yuvarlağı pürüzsüz görünsün. */
static Orgu orgu_kur(const Dekor *d)
{
    size_t n = 0;
    for (int p = 0; p < d->parca_sayisi; ++p) {
        n += d->parcalar[p].sayi;
    }
    const Ucgen **ucgenler = ayir_ya_da_cik(n, sizeof *ucgenler);
    int *parcalar = ayir_ya_da_cik(n, sizeof *parcalar);
    Kose *koseler = ayir_ya_da_cik(3 * n, sizeof *koseler);
    size_t t = 0;
    for (int p = 0; p < d->parca_sayisi; ++p) {
        for (size_t i = 0; i < d->parcalar[p].sayi; ++i, ++t) {
            ucgenler[t] = &d->parcalar[p].ucgenler[i];
            parcalar[t] = p;
            for (uint32_t k = 0; k < 3; ++k) {
                const Vec3 v = ucgen_kosesi(ucgenler[t], k);
                koseler[3 * t + k] = (Kose){llround(v.x * 1e5), llround(v.y * 1e5),
                                            llround(v.z * 1e5), p, (uint32_t)t, k};
            }
        }
    }
    qsort(koseler, 3 * n, sizeof *koseler, kose_sirala);

    Vec3 *normaller = ayir_ya_da_cik(3 * n, sizeof *normaller);
    uint32_t *temsilci = ayir_ya_da_cik(3 * n, sizeof *temsilci);
    const double esik = cos(38.0 * PI / 180.0);
    for (size_t i = 0; i < 3 * n;) {
        size_t son = i + 1;
        while (son < 3 * n && koseler[son].x == koseler[i].x && koseler[son].y == koseler[i].y &&
               koseler[son].z == koseler[i].z && koseler[son].parca == koseler[i].parca) {
            ++son;
        }
        for (size_t a = i; a < son; ++a) {
            const Ucgen *ua = ucgenler[koseler[a].ucgen];
            Vec3 toplam = vec3(0.0, 0.0, 0.0);
            for (size_t b = i; b < son; ++b) {
                const Ucgen *ub = ucgenler[koseler[b].ucgen];
                if (vec3_nokta(ua->normal, ub->normal) > esik) {
                    const Vec3 alan = vec3_capraz(vec3_cikar(ub->b, ub->a), vec3_cikar(ub->c, ub->a));
                    toplam = vec3_topla(toplam, alan);
                }
            }
            const uint32_t no = 3 * koseler[a].ucgen + koseler[a].kose;
            normaller[no] = vec3_uzunluk_kare(toplam) > 1e-24 ? vec3_normalize(toplam) : ua->normal;
            temsilci[no] = no;
            for (size_t b = i; b < a; ++b) {
                const uint32_t oteki = 3 * koseler[b].ucgen + koseler[b].kose;
                if (temsilci[oteki] == oteki && vec3_nokta(normaller[oteki], normaller[no]) > 0.9995) {
                    temsilci[no] = oteki;
                    break;
                }
            }
        }
        i = son;
    }

    Orgu orgu = {.dugumler = ayir_ya_da_cik(3 * n, sizeof(Dugum)),
                 .sira = ayir_ya_da_cik(3 * n, sizeof(uint32_t)),
                 .ucgen_sayisi = n};
    uint32_t *yeni = ayir_ya_da_cik(3 * n, sizeof *yeni);
    for (size_t i = 0; i < 3 * n; ++i) {
        const uint32_t r = temsilci[i];
        if (yeni[r] == 0) {
            orgu.dugumler[orgu.dugum_sayisi++] =
                (Dugum){ucgen_kosesi(ucgenler[r / 3], r % 3), normaller[r], parcalar[r / 3]};
            yeni[r] = (uint32_t)orgu.dugum_sayisi;
        }
        orgu.sira[i] = yeni[r] - 1;
    }
    free(yeni);
    free(temsilci);
    free(normaller);
    free(koseler);
    free(parcalar);
    free(ucgenler);
    return orgu;
}

/* --- Yazma --- */

static void yaz(FILE *f, const void *veri, size_t boy, size_t sayi)
{
    if (fwrite(veri, boy, sayi, f) != sayi) {
        fputs("HATA: dosya yazilamadi\n", stderr);
        exit(1);
    }
}

static void yaz_u32(FILE *f, uint32_t x) { yaz(f, &x, sizeof x, 1); }
static void yaz_f32(FILE *f, double x) { const float y = (float)x; yaz(f, &y, sizeof y, 1); }
static void yaz_vec(FILE *f, Vec3 v) { yaz_f32(f, v.x); yaz_f32(f, v.y); yaz_f32(f, v.z); }

static double eksen(Vec3 v, int k) { return k == 0 ? v.x : k == 1 ? v.y : v.z; }

/* Konumlar kutunun içinde 16 bite yuvarlanıyor ve her sayı bir öncekinden farkıyla
 * yazılıyor: komşu köşeler birbirine yakın olduğu için dosya çok daha iyi sıkışıyor. */
static void konumlari_yaz(FILE *f, const Vec3 *yerler, size_t sayi, size_t adim)
{
    Vec3 az = vec3(1e30, 1e30, 1e30);
    Vec3 cok = vec3(-1e30, -1e30, -1e30);
    for (size_t i = 0; i < sayi; ++i) {
        const Vec3 v = *(const Vec3 *)((const char *)yerler + i * adim);
        az = vec3(fmin(az.x, v.x), fmin(az.y, v.y), fmin(az.z, v.z));
        cok = vec3(fmax(cok.x, v.x), fmax(cok.y, v.y), fmax(cok.z, v.z));
    }
    yaz_vec(f, az);
    yaz_vec(f, vec3_cikar(cok, az));
    uint16_t *tampon = ayir_ya_da_cik(sayi, sizeof *tampon);
    for (int k = 0; k < 3; ++k) {
        uint16_t onceki = 0;
        const double boy = fmax(eksen(cok, k) - eksen(az, k), 1e-9);
        for (size_t i = 0; i < sayi; ++i) {
            const Vec3 v = *(const Vec3 *)((const char *)yerler + i * adim);
            const uint16_t q = (uint16_t)(65535.0 * (eksen(v, k) - eksen(az, k)) / boy + 0.5);
            tampon[i] = (uint16_t)(q - onceki);
            onceki = q;
        }
        yaz(f, tampon, sizeof *tampon, sayi);
    }
    free(tampon);
}

/* --- Dolaylı ışık --- */

/* Köşeye yarıküreden gelen ortalama ışık. İlk yönler düzenli dağıtılıyor (Fibonacci), her
 * köşede rastgele döndürülüyor: tümüyle rastgele yönlere göre çok daha az gürültü bırakıyor. */
static Vec3 gelen_isik(const Sahne *sahne, Vec3 yer, Vec3 normal, int sekme, Rng *rng)
{
    const Vec3 yardimci = fabs(normal.x) < 0.6 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
    const Vec3 x = vec3_normalize(vec3_capraz(yardimci, normal));
    const Vec3 y = vec3_capraz(normal, x);
    const double donus = rng_birim(rng);
    Vec3 toplam = vec3(0.0, 0.0, 0.0);
    for (int i = 0; i < ISIK_ORNEGI; ++i) {
        const double u = (i + rng_birim(rng)) / ISIK_ORNEGI;
        const double aci = 2.0 * PI * fmod(i * 0.6180339887498949 + donus, 1.0);
        const double r = sqrt(u);
        const Vec3 yon = vec3_topla(vec3_olcekle(normal, sqrt(1.0 - u)),
                                    vec3_topla(vec3_olcekle(x, r * cos(aci)), vec3_olcekle(y, r * sin(aci))));
        const Isin isin = {.kaynak = vec3_topla(yer, vec3_olcekle(normal, 2e-3)), .yon = vec3_normalize(yon)};
        toplam = vec3_topla(toplam, yol_rengi(sahne, isin, sekme, rng));
    }
    return vec3_olcekle(toplam, 1.0 / ISIK_ORNEGI);
}

/* Karekök: göz koyu tonlardaki basamağı görür, açık tonlardakini görmez. */
static uint8_t isik_bayti(double x)
{
    return (uint8_t)(255.0 * sqrt(fmin(fmax(x, 0.0), 2.0) / 2.0) + 0.5);
}

/* Seyrek ızgaranın köşesi tam sahnenin yüzeyine göre biraz içeride kalabiliyor. Işınlar orada
 * başlasa hemen taşa çarpar, köşe kapkara çıkardı: başlangıç, dışarıdan bakılarak asıl yüzeye
 * taşınıyor. */
static Vec3 yuzeye_tasi(const Sahne *sahne, Vec3 yer, Vec3 normal, double pay)
{
    const Isin isin = {.kaynak = vec3_topla(yer, vec3_olcekle(normal, pay)), .yon = vec3_olcekle(normal, -1.0)};
    Carpma c;
    return sahne_kesis(sahne, isin, 0.0, 2.0 * pay, &c) ? c.nokta : yer;
}

static void orguyu_yaz(FILE *f, const Dekor *d, const Orgu *o, double pay)
{
    yaz_u32(f, (uint32_t)o->dugum_sayisi);
    yaz_u32(f, (uint32_t)o->ucgen_sayisi);
    yaz_u32(f, (uint32_t)d->parca_sayisi);
    for (int p = 0; p < d->parca_sayisi; ++p) {
        yaz_vec(f, d->malzemeler[p].renk);
    }
    konumlari_yaz(f, &o->dugumler[0].yer, o->dugum_sayisi, sizeof(Dugum));

    const int n = (int)o->dugum_sayisi;
    uint8_t *tek = ayir_ya_da_cik(o->dugum_sayisi, 3);
    uint8_t *hepsi = ayir_ya_da_cik(o->dugum_sayisi, 3);
    const Sahne *sahne = &d->sahne;
#pragma omp parallel for schedule(dynamic, 64) num_threads(IS_PARCACIGI)
    for (int i = 0; i < n; ++i) {
        const Dugum *g = &o->dugumler[i];
        Rng rng = rng_kur((uint64_t)i);
        const Vec3 yer = yuzeye_tasi(sahne, g->yer, g->normal, pay);
        const Vec3 a = gelen_isik(sahne, yer, g->normal, 0, &rng);
        const Vec3 b = gelen_isik(sahne, yer, g->normal, SEKME - 1, &rng);
        for (int k = 0; k < 3; ++k) {
            tek[(size_t)k * (size_t)n + (size_t)i] = isik_bayti(eksen(a, k));
            hepsi[(size_t)k * (size_t)n + (size_t)i] = isik_bayti(eksen(b, k));
        }
    }
    int8_t *normaller = ayir_ya_da_cik(o->dugum_sayisi, 3);
    uint8_t *parcalar = ayir_ya_da_cik(o->dugum_sayisi, 1);
    for (size_t i = 0; i < o->dugum_sayisi; ++i) {
        for (int k = 0; k < 3; ++k) {
            normaller[(size_t)k * o->dugum_sayisi + i] = (int8_t)lround(127.0 * eksen(o->dugumler[i].normal, k));
        }
        parcalar[i] = (uint8_t)o->dugumler[i].parca;
    }
    yaz(f, normaller, 1, 3 * o->dugum_sayisi);
    yaz(f, parcalar, 1, o->dugum_sayisi);
    yaz(f, tek, 1, 3 * o->dugum_sayisi);
    yaz(f, hepsi, 1, 3 * o->dugum_sayisi);
    int32_t onceki = 0;
    int32_t *farklar = ayir_ya_da_cik(3 * o->ucgen_sayisi, sizeof *farklar);
    for (size_t i = 0; i < 3 * o->ucgen_sayisi; ++i) {
        farklar[i] = (int32_t)o->sira[i] - onceki;
        onceki = (int32_t)o->sira[i];
    }
    /* Dört baytın en üsttekileri hep 0 ya da 255: ayrı ayrı yazılınca sıkışıp kayboluyorlar. */
    for (int b = 0; b < 4; ++b) {
        for (size_t i = 0; i < 3 * o->ucgen_sayisi; ++i) {
            tek[i % o->dugum_sayisi] = (uint8_t)((uint32_t)farklar[i] >> (8 * b));
            if (i % o->dugum_sayisi == o->dugum_sayisi - 1 || i == 3 * o->ucgen_sayisi - 1) {
                yaz(f, tek, 1, i % o->dugum_sayisi + 1);
            }
        }
    }
    free(farklar);
    free(parcalar);
    free(normaller);
    free(hepsi);
    free(tek);
}

/* --- İlk çarpma noktaları --- */

static void noktalari_yaz(FILE *f, const Dekor *d, const Kamera *kamera, double gok_uzakligi)
{
    Vec3 *yerler = ayir_ya_da_cik(NOKTA, sizeof *yerler);
    uint8_t *renkler = ayir_ya_da_cik(NOKTA, 7);
    const Sahne *sahne = &d->sahne;
    const double carpan = exp2(d->poz);
#pragma omp parallel for schedule(dynamic, 64) num_threads(IS_PARCACIGI)
    for (int i = 0; i < NOKTA; ++i) {
        Rng rng = rng_kur(0x5000000u + (uint64_t)i);
        /* R2 dizisi: noktalar görüntüye eşit dağılır, düzenli bir ızgara da görünmez. */
        const double u = fmod(0.5 + i * 0.7548776662466927, 1.0);
        const double v = fmod(0.5 + i * 0.5698402909980532, 1.0);
        const Isin isin = kamera_isin(kamera, u, v);
        Carpma c;
        const bool var = sahne_kesis(sahne, isin, YUZEY_EPSILON, (double)INFINITY, &c) && c.t < gok_uzakligi;
        yerler[i] = isin_nokta(isin, var ? c.t : gok_uzakligi);
        Vec3 toplam = vec3(0.0, 0.0, 0.0);
        for (int s = 0; s < NOKTA_ORNEGI; ++s) {
            toplam = vec3_topla(toplam, yol_rengi(sahne, isin, SEKME, &rng));
            if (s == 0 || s == NOKTA_ORNEGI - 1) {
                for (int k = 0; k < 3; ++k) {
                    renkler[(size_t)((s == 0 ? 0 : 3) + k) * NOKTA + (size_t)i] =
                        renk_bayta(carpan * eksen(toplam, k) / (s + 1));
                }
            }
        }
        renkler[(size_t)6 * NOKTA + (size_t)i] = !var ? 0 : c.malzeme.kirilma_indisi > 0.0 ? 3 : c.malzeme.yansitma > 0.0 ? 2 : 1;
    }
    yaz_u32(f, NOKTA);
    konumlari_yaz(f, yerler, NOKTA, sizeof *yerler);
    yaz(f, renkler, 7, NOKTA);
    free(renkler);
    free(yerler);
}

/* --- Işın yolları --- */

/* yol_rengi ile aynı adımlar, uğradığı yerleri not ederek. Tür: 0 göz, 1 mat yüzey, 2 yansıma,
 * 3 cam, 4 gökyüzü; 8 eklenmişse nokta güneşi görüyor. */
static void yollari_yaz(FILE *f, const Dekor *d, const Kamera *kamera)
{
    const Sahne *sahne = &d->sahne;
    yaz_u32(f, YOL);
    for (int i = 0; i < YOL; ++i) {
        Rng rng = rng_kur(0x9000000u + (uint64_t)i);
        /* İlk yolların bir kısmı ortadaki küreye nişan alıyor: camdan geçen yol da bulunsun. */
        const double genis = d->kure_var && i % 4 == 0 ? 0.12 : 1.0;
        const double u = 0.5 + genis * (rng_birim(&rng) - 0.5);
        const double v = 0.5 + genis * (rng_birim(&rng) - 0.5) + (genis < 1.0 ? 0.10 : 0.0);
        Isin isin = kamera_isin(kamera, u, v);
        Vec3 yerler[YOL_KOSE] = {isin.kaynak};
        uint32_t turler[YOL_KOSE] = {0};
        uint32_t n = 1;
        while (n < YOL_KOSE) {
            Carpma c;
            if (!sahne_kesis(sahne, isin, YUZEY_EPSILON, (double)INFINITY, &c)) {
                yerler[n] = isin_nokta(isin, 26.0);
                turler[n++] = 4;
                break;
            }
            yerler[n] = c.nokta;
            Vec3 yon;
            if (c.malzeme.kirilma_indisi > 0.0) {
                Vec3 kirilan;
                const double pay = cam_yansimasi(isin.yon, &c, &kirilan);
                turler[n] = 3;
                yon = rng_birim(&rng) < pay ? vec3_yansit(isin.yon, c.normal) : kirilan;
            } else if (rng_birim(&rng) < c.malzeme.yansitma) {
                turler[n] = 2;
                yon = vec3_yansit(isin.yon, c.yansima_normali);
            } else {
                turler[n] = 1u + (gunes_isigi(sahne, &c).x > 0.0 ? 8u : 0u);
                yon = yarikure_yonu(c.normal, &rng);
            }
            ++n;
            isin = (Isin){.kaynak = c.nokta, .yon = yon};
        }
        yaz_u32(f, n);
        for (uint32_t k = 0; k < n; ++k) {
            yaz_u32(f, turler[k]);
            yaz_vec(f, yerler[k]);
        }
    }
}

/* --- Kutu ağacı --- */

typedef struct {
    uint32_t dugum, kat;
} Is;

static bool kutuya_girer(const Kutu *k, Isin isin, double en_cok, double *giris)
{
    double a = 0.0;
    double b = en_cok;
    for (int e = 0; e < 3; ++e) {
        const double ters = 1.0 / eksen(isin.yon, e);
        const double p = (eksen(k->en_az, e) - eksen(isin.kaynak, e)) * ters;
        const double q = (eksen(k->en_cok, e) - eksen(isin.kaynak, e)) * ters;
        a = fmax(a, fmin(p, q));
        b = fmin(b, fmax(p, q));
    }
    *giris = a;
    return a <= b;
}

static void agaci_yaz(FILE *f, const Dekor *tam, const Kamera *kamera, double u, double v)
{
    size_t n = 0;
    for (int p = 0; p < tam->parca_sayisi; ++p) {
        n += tam->parcalar[p].sayi;
    }
    Ucgen *hepsi = ayir_ya_da_cik(n, sizeof *hepsi);
    size_t t = 0;
    for (int p = 0; p < tam->parca_sayisi; ++p) {
        memcpy(hepsi + t, tam->parcalar[p].ucgenler, tam->parcalar[p].sayi * sizeof *hepsi);
        t += tam->parcalar[p].sayi;
    }
    Bvh bvh;
    if (!bvh_kur(&bvh, hepsi, n)) {
        exit(1);
    }
    yaz_u32(f, (uint32_t)n);
    yaz_u32(f, (uint32_t)bvh.dugum_sayisi);

    Is *kuyruk = ayir_ya_da_cik(bvh.dugum_sayisi, sizeof *kuyruk);
    uint32_t bas = 0;
    uint32_t son = 1;
    while (bas < son) {
        const Is is = kuyruk[bas++];
        const BvhDugum *d = &bvh.dugumler[is.dugum];
        if (d->sayi == 0 && is.kat < AGAC_KATI) {
            kuyruk[son++] = (Is){(uint32_t)d->ilk, is.kat + 1};
            kuyruk[son++] = (Is){(uint32_t)d->ilk + 1, is.kat + 1};
        }
    }
    yaz_u32(f, son);
    for (uint32_t i = 0; i < son; ++i) {
        const BvhDugum *d = &bvh.dugumler[kuyruk[i].dugum];
        yaz_f32(f, kuyruk[i].kat);
        yaz_vec(f, d->kutu.en_az);
        yaz_vec(f, d->kutu.en_cok);
    }

    /* Tek ışının ağaçtaki yolu: src/bvh.c'deki dolaşmanın aynısı, her adımı not ederek. */
    const Isin isin = kamera_isin(kamera, u, v);
    uint32_t kutu_testi = 1;
    uint32_t ucgen_testi = 0;
    struct { uint32_t dugum; double giris; uint32_t kat; } yigin[BVH_EN_DERIN];
    int bekleyen = 0;
    uint32_t dugum = 0;
    uint32_t kat = 0;
    double en_yakin = (double)INFINITY;
    typedef struct { uint32_t dugum, girdi, kat; } Adim;
    Adim *adimlar = ayir_ya_da_cik(4096, sizeof *adimlar);
    uint32_t adim = 0;
    adimlar[adim++] = (Adim){0, 1, 0};
    for (;;) {
        const BvhDugum *d = &bvh.dugumler[dugum];
        bool indi = false;
        if (d->sayi == 0) {
            double g[2];
            bool var[2];
            for (uint32_t i = 0; i < 2; ++i) {
                var[i] = kutuya_girer(&bvh.dugumler[d->ilk + i].kutu, isin, en_yakin, &g[i]);
                ++kutu_testi;
                if (adim < 4096) {
                    adimlar[adim++] = (Adim){(uint32_t)d->ilk + i, var[i], kat + 1};
                }
            }
            const uint32_t yakin = var[0] && (!var[1] || g[0] <= g[1]) ? 0 : 1;
            if (var[0] && var[1]) {
                yigin[bekleyen].dugum = (uint32_t)d->ilk + 1 - yakin;
                yigin[bekleyen].giris = g[1 - yakin];
                yigin[bekleyen++].kat = kat + 1;
            }
            if (var[0] || var[1]) {
                dugum = (uint32_t)d->ilk + yakin;
                ++kat;
                indi = true;
            }
        } else {
            for (size_t i = 0; i < d->sayi; ++i) {
                ++ucgen_testi;
                ucgen_kesis(&hepsi[d->ilk + i], isin, YUZEY_EPSILON, en_yakin, &en_yakin);
            }
        }
        if (indi) {
            continue;
        }
        bool bitti = false;
        do {
            if (bekleyen == 0) {
                bitti = true;
                break;
            }
            --bekleyen;
        } while (yigin[bekleyen].giris >= en_yakin);
        if (bitti) {
            break;
        }
        dugum = yigin[bekleyen].dugum;
        kat = yigin[bekleyen].kat;
    }
    yaz_vec(f, isin.kaynak);
    yaz_vec(f, isin_nokta(isin, en_yakin < 200.0 ? en_yakin : 60.0));
    yaz_u32(f, kutu_testi);
    yaz_u32(f, ucgen_testi);
    yaz_u32(f, adim);
    for (uint32_t i = 0; i < adim; ++i) {
        const BvhDugum *d = &bvh.dugumler[adimlar[i].dugum];
        yaz_f32(f, adimlar[i].kat + (adimlar[i].girdi ? 0.0 : 0.5));
        yaz_vec(f, d->kutu.en_az);
        yaz_vec(f, d->kutu.en_cok);
    }
    printf("  agac: %u ucgen, %u kutu; isin %u kutu, %u ucgen denedi, uzaklik %.2f\n", (unsigned)n,
           (unsigned)bvh.dugum_sayisi, kutu_testi, ucgen_testi, en_yakin);
    free(adimlar);
    free(kuyruk);
    bvh_birak(&bvh);
    free(hepsi);
}

static FILE *dosya_ac(const char *ad)
{
    char yol[260];
    snprintf(yol, sizeof yol, "build/veri_%s.bin", ad);
    FILE *f = fopen(yol, "wb");
    if (f == NULL) {
        fprintf(stderr, "HATA: %s acilamadi\n", yol);
        exit(1);
    }
    return f;
}

static void dosyayi_kapat(FILE *f)
{
    if (fclose(f) != 0) {
        fputs("HATA: dosya yazilamadi\n", stderr);
        exit(1);
    }
}

/* Geometri az üçgenli, ışık ise tam sahneden: ışınlar tam sahnenin ağaçlarında dolaşıyor. */
static void geometriyi_yaz(const char *ad, const Dekor *tam, void (*az_kur)(Dekor *), int yer_parcasi, double pay)
{
    static Dekor az;
    az = (Dekor){0};
    az_kur(&az);
    Orgu orgu = orgu_kur(&az);
    /* Arazinin üçgenleri aşağı bakıyor. Program normali ışına göre çevirdiği için orada fark
     * etmiyor; burada ışık toprağın altından toplanırdı. */
    for (size_t i = 0; i < orgu.dugum_sayisi; ++i) {
        Dugum *g = &orgu.dugumler[i];
        if (g->parca == yer_parcasi && g->normal.y < 0.0) {
            g->normal = vec3_olcekle(g->normal, -1.0);
        }
    }
    printf("%s: %u ucgen, %u kose\n", ad, (unsigned)orgu.ucgen_sayisi, (unsigned)orgu.dugum_sayisi);
    memcpy(az.malzemeler, tam->malzemeler, sizeof az.malzemeler);
    az.sahne = tam->sahne;
    FILE *f = dosya_ac(ad);
    orguyu_yaz(f, &az, &orgu, pay);
    dosyayi_kapat(f);
    free(orgu.dugumler);
    free(orgu.sira);
    dekor_birak(&az);
}

static void panoyu_yaz(const char *ad, const Dekor *d)
{
    enum { EN = 1024, BOY = 512, ORNEK = 64 };
    uint8_t *rgb = ayir_ya_da_cik((size_t)EN * BOY, 3);
    const double carpan = exp2(d->poz) / ORNEK;
#pragma omp parallel for schedule(dynamic) num_threads(IS_PARCACIGI)
    for (int y = 0; y < BOY; ++y) {
        for (int x = 0; x < EN; ++x) {
            Rng rng = rng_kur(0xA000000u + (uint64_t)y * EN + (uint64_t)x);
            Vec3 toplam = vec3(0.0, 0.0, 0.0);
            for (int i = 0; i < ORNEK; ++i) {
                const double boylam = 2.0 * PI * ((x + rng_birim(&rng)) / EN - 0.5);
                const double enlem = PI * (0.5 - (y + rng_birim(&rng)) / BOY);
                const Vec3 yon = vec3(cos(enlem) * sin(boylam), sin(enlem), -cos(enlem) * cos(boylam));
                const Isin isin = {.kaynak = d->kamera_konumu, .yon = vec3_normalize(yon)};
                toplam = vec3_topla(toplam, yol_rengi(&d->sahne, isin, SEKME, &rng));
            }
            for (int k = 0; k < 3; ++k) {
                rgb[3 * ((size_t)y * EN + (size_t)x) + (size_t)k] = renk_bayta(carpan * eksen(toplam, k));
            }
        }
    }
    char yol[260];
    snprintf(yol, sizeof yol, "build/pano_%s.bmp", ad);
    if (bmp_yaz(yol, EN, BOY, rgb) != BMP_TAMAM) {
        fprintf(stderr, "HATA: %s yazilamadi\n", yol);
        exit(1);
    }
    printf("%s panosu tamam\n", ad);
    free(rgb);
}

int main(int argc, char **argv)
{
    const char *sahne = argc > 1 ? argv[1] : "";
    const bool pano = argc > 2 && strcmp(argv[2], "pano") == 0;
    /* Yalnızca kutu ağacı: ışık hesabı dakikalar sürüyor, ağaç birkaç saniye. */
    const bool agac = argc > 2 && strcmp(argv[2], "agac") == 0;
    static Dekor tam;
    const bool sarnic = strcmp(sahne, "sarnic") == 0;
    const bool kapadokya = strcmp(sahne, "kapadokya") == 0;
    if (!(sarnic ? sarnic_kur_tam(&tam) : kapadokya ? kapadokya_kur_tam(&tam) : domino_kur(&tam))) {
        return 1;
    }
    Kamera kamera;
    dekor_kamerasi(&tam, &kamera, 16.0 / 9.0);
    if (pano) {
        panoyu_yaz(sahne, &tam);
    } else if (sarnic) {
        geometriyi_yaz("sarnic", &tam, sarnic_az, -1, 0.006);
        FILE *f = dosya_ac("sarnic-isin");
        noktalari_yaz(f, &tam, &kamera, 58.0);
        yollari_yaz(f, &tam, &kamera);
        dosyayi_kapat(f);
    } else if (kapadokya) {
        if (!agac) {
            geometriyi_yaz("kapadokya", &tam, kapadokya_az, KAPADOKYA_ARAZI, 0.08);
        }
        FILE *f = dosya_ac("kapadokya-agac");
        /* Işın kırmızı balona gidiyor. */
        agaci_yaz(f, &tam, &kamera, 0.411, 0.262);
        dosyayi_kapat(f);
    }
    dekor_birak(&tam);
    return 0;
}
