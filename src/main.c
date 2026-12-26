#include "cizim.h"
#include "dekor.h"
#include "domino.h"
#include "kamera.h"
#include "kapadokya.h"
#include "ornek.h"
#include "render.h"
#include "sarnic.h"

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    VARSAYILAN_GENISLIK = 320,
    VARSAYILAN_YUKSEKLIK = 180,
    VARSAYILAN_IZGARA = 4,
    VARSAYILAN_SEKME = 8,
    /* Yanlış yazılmış bir sayı dizüstünü uzun süre yük altında bırakmasın. Süre
     * ızgaranın karesiyle arttığı için onun sınırı ayrıca düşük. */
    EN_BUYUK_KENAR = 7680,
    EN_BUYUK_IZGARA = 16
};

/* Render bitmedi ama hata da yok: derleme betiği bunu görünce mola verip sürdürüyor. */
enum { CIKIS_YARIM = 3 };

typedef struct {
    const char *yol;
    CizimAyari ayar;
    /* NULL ise deneme sahnesi. */
    DekorKurucu kurucu;
    int satir_siniri;
} Secenekler;

/* atoi değil strtol: atoi "abc" ile "0"ı ayırt edemez, taşmada tanımsızdır. */
static bool sayi_oku(const char *metin, int en_buyuk, int *sonuc)
{
    char *son = NULL;
    errno = 0;
    const long deger = strtol(metin, &son, 10);
    if (errno != 0 || son == metin || *son != '\0' || deger < 1 || deger > en_buyuk) {
        return false;
    }
    *sonuc = (int)deger;
    return true;
}

static bool sahne_oku(const char *metin, DekorKurucu *kurucu)
{
    static const struct {
        const char *ad;
        DekorKurucu kurucu;
    } SAHNELER[] = {
        {"ornek", NULL},
        {"kapadokya", kapadokya_kur},
        {"sarnic", sarnic_kur},
        {"domino", domino_kur},
    };
    for (size_t i = 0; i < sizeof SAHNELER / sizeof SAHNELER[0]; ++i) {
        if (strcmp(metin, SAHNELER[i].ad) == 0) {
            *kurucu = SAHNELER[i].kurucu;
            return true;
        }
    }
    return false;
}

static bool secenekleri_oku(int argc, char **argv, Secenekler *s)
{
    CizimAyari *ayar = &s->ayar;
    if (argc == 3 || argc > 9) {
        return false;
    }
    if (argc >= 2) {
        s->yol = argv[1];
    }
    if (argc >= 4 && !(sayi_oku(argv[2], EN_BUYUK_KENAR, &ayar->genislik) &&
                       sayi_oku(argv[3], EN_BUYUK_KENAR, &ayar->yukseklik))) {
        return false;
    }
    if (argc >= 5 && !sayi_oku(argv[4], EN_BUYUK_IZGARA, &ayar->izgara)) {
        return false;
    }
    if (argc >= 6) {
        if (strcmp(argv[5], "hizli") == 0) {
            ayar->yontem = YONTEM_HIZLI;
        } else if (strcmp(argv[5], "yol") != 0) {
            return false;
        }
    }
    if (argc >= 7 && !sayi_oku(argv[6], EN_COK_IS_PARCACIGI, &ayar->is_parcacigi)) {
        return false;
    }
    if (argc >= 8 && !sahne_oku(argv[7], &s->kurucu)) {
        return false;
    }
    return argc < 9 || sayi_oku(argv[8], EN_BUYUK_KENAR, &s->satir_siniri);
}

static void kullanim_yaz(void)
{
    fprintf(stderr,
            "Kullanim: isin [cikti.bmp [genislik yukseklik [izgara [yontem\n"
            "               [is_parcacigi [sahne [satir_siniri]]]]]]]\n"
            "  genislik, yukseklik: 1-%d\n"
            "  izgara: 1-%d, piksel basina izgara*izgara ornek\n"
            "  yontem: yol (path tracing, varsayilan) ya da hizli (gurultusuz onizleme)\n"
            "  is_parcacigi: 1-%d\n"
            "  sahne: ornek (varsayilan), sarnic, kapadokya ya da domino\n"
            "  satir_siniri: bu kadar satirdan sonra dur; ayni komut kaldigi yerden surer\n",
            EN_BUYUK_KENAR, EN_BUYUK_IZGARA, EN_COK_IS_PARCACIGI);
}

static int render_et(const Secenekler *s, const Sahne *sahne, const Kamera *kamera)
{
    const CizimAyari *ayar = &s->ayar;
    int hazir;
    const RenderKod kod = render_al(sahne, kamera, ayar, s->yol, s->satir_siniri, &hazir);
    if (kod != RENDER_BITTI && kod != RENDER_YARIM) {
        fprintf(stderr, "HATA: %s: %s\n", s->yol, render_kod_metni(kod));
        return EXIT_FAILURE;
    }
    if (kod == RENDER_YARIM) {
        printf("%d/%d satir hazir, ayni komut kaldigi yerden surer\n", hazir, ayar->yukseklik);
        return CIKIS_YARIM;
    }
    printf("%dx%d, piksel basina %d ornek, %d is parcacigi -> %s\n", ayar->genislik,
           ayar->yukseklik, ayar->izgara * ayar->izgara, ayar->is_parcacigi, s->yol);
    return EXIT_SUCCESS;
}

static int ornek_ciz(Secenekler *s, double en_boy)
{
    /* Path tracing'de zemin hem güneşi hem bütün gökyüzünü alır ve beyaza taşar;
     * fotoğraf makinesi gibi pozu kısmak ışıkların birbirine oranını bozmaz. */
    s->ayar.poz = s->ayar.yontem == YONTEM_YOL ? -0.7 : 0.0;

    Kamera kamera;
    Ornek ornek;
    if (!ornek_kamerasi(&kamera, en_boy)) {
        fprintf(stderr, "HATA: kamera ayarlari gecersiz\n");
        return EXIT_FAILURE;
    }
    if (!ornek_kur(&ornek)) {
        return EXIT_FAILURE;
    }
    const int cikis = render_et(s, &ornek.sahne, &kamera);
    ornek_birak(&ornek);
    return cikis;
}

static int dekor_ciz(Secenekler *s, double en_boy)
{
    Dekor dekor;
    if (!s->kurucu(&dekor)) {
        fprintf(stderr, "HATA: sahne icin bellek yetmedi\n");
        return EXIT_FAILURE;
    }
    s->ayar.poz = dekor.poz;

    int cikis = EXIT_FAILURE;
    Kamera kamera;
    if (dekor_kamerasi(&dekor, &kamera, en_boy)) {
        cikis = render_et(s, &dekor.sahne, &kamera);
    } else {
        fprintf(stderr, "HATA: kamera ayarlari gecersiz\n");
    }
    dekor_birak(&dekor);
    return cikis;
}

int main(int argc, char **argv)
{
    Secenekler secenekler = {
        .yol = "build/cikti.bmp",
        .ayar = {.genislik = VARSAYILAN_GENISLIK,
                 .yukseklik = VARSAYILAN_YUKSEKLIK,
                 .izgara = VARSAYILAN_IZGARA,
                 .sekme = VARSAYILAN_SEKME,
                 .yontem = YONTEM_YOL,
                 .is_parcacigi = EN_COK_IS_PARCACIGI},
    };
    if (!secenekleri_oku(argc, argv, &secenekler)) {
        kullanim_yaz();
        return EXIT_FAILURE;
    }

    /* En-boy oranı 16/9 sabiti değil gerçek piksel sayısından: 321x180 gibi
     * boyutlarda küreler yumurtaya dönmesin. */
    const double en_boy = (double)secenekler.ayar.genislik / secenekler.ayar.yukseklik;
    return secenekler.kurucu != NULL ? dekor_ciz(&secenekler, en_boy)
                                     : ornek_ciz(&secenekler, en_boy);
}
