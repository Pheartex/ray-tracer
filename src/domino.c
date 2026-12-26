#include "domino.h"

#include <math.h>

/* Komşu taşların ön yüzleri arasındaki yol. */
static const double ARALIK = 0.235;

static const Vec3 MERKEZ = {0.0, 0.0, -5.0};

Vec3 domino_noktasi(const DominoTasi *tas, Vec3 yerel)
{
    const double c = cos(tas->egim);
    const double s = sin(tas->egim);
    const double ileri = yerel.x * c + yerel.y * s;
    const double yukari = -yerel.x * s + yerel.y * c;
    const Vec3 on = vec3(cos(tas->yon), 0.0, sin(tas->yon));
    const Vec3 yan = vec3(-on.z, 0.0, on.x);
    return vec3_topla(vec3_topla(tas->yer, vec3(0.0, yukari, 0.0)),
                      vec3_topla(vec3_olcekle(on, ileri), vec3_olcekle(yan, yerel.z)));
}

/* İki taşın birbirine bakan yüzleri arasındaki en kısa uzaklık; eksiyse iç içeler. Az
 * eğik taşta ön üst köşe sonrakinin arkasına değer. Çok yatık taşlar ise neredeyse yüz
 * yüzedir ve sonrakinin arka alt köşesi önce değebilir. Sarmal kıvrıldığı için taşlar
 * paralel değil; bu yüzden her kenarın iki ucuna da bakılıyor. */
static double komsu_uzakligi(const DominoTasi *tas, const DominoTasi *sonraki)
{
    const Vec3 arka = domino_noktasi(sonraki, vec3(-DOMINO_KALINLIK, 0.0, 0.0));
    const Vec3 geri = vec3_cikar(domino_noktasi(sonraki, vec3(-1.0, 0.0, 0.0)), sonraki->yer);
    const Vec3 ileri = vec3_cikar(domino_noktasi(tas, vec3(1.0, 0.0, 0.0)), tas->yer);
    double en_az = (double)INFINITY;
    for (int i = -1; i <= 1; i += 2) {
        const double yan = i * DOMINO_EN / 2.0;
        const Vec3 ust = domino_noktasi(tas, vec3(0.0, DOMINO_BOY, yan));
        const Vec3 alt = domino_noktasi(sonraki, vec3(-DOMINO_KALINLIK, 0.0, yan));
        en_az = fmin(en_az, vec3_nokta(vec3_cikar(ust, arka), geri));
        en_az = fmin(en_az, vec3_nokta(vec3_cikar(alt, tas->yer), ileri));
    }
    return en_az;
}

/* Taş, sonrakine yaslandığı açıya kadar devrilir. Düz bir dizide açının formülü var:
 * boy * sin(a - b) = aralık * cos(b) - kalınlık. Sarmalda hangi köşenin değeceği de
 * değiştiği için ikiye bölme kullanılıyor; uzaklık eğim arttıkça hep azalıyor. */
static double yaslanma_egimi(DominoTasi tas, const DominoTasi *sonraki)
{
    double dik = 0.0;
    double yatik = PI / 2.0;
    for (int i = 0; i < 50; ++i) {
        tas.egim = 0.5 * (dik + yatik);
        if (komsu_uzakligi(&tas, sonraki) > 0.0) {
            dik = tas.egim;
        } else {
            yatik = tas.egim;
        }
    }
    return dik;
}

int domino_diz(DominoTasi *taslar, int *cephe)
{
    /* Arşimet sarmalı: her turda yarıçap aynı miktarda azalır, kollar arasındaki yol
     * hep aynı genişlikte kalır. */
    const double tur_payi = 0.80;
    const double ic_yaricap = 1.35;
    const double azalma = tur_payi / (2.0 * PI);
    /* Dalganın başı kameranın tam önüne denk gelsin diye bu açıdan başlıyor. */
    double aci = 3.60;
    double r = 4.3;
    int sayi = 0;
    while (sayi < DOMINO_EN_COK && r > ic_yaricap) {
        const double c = cos(aci);
        const double s = sin(aci);
        taslar[sayi++] = (DominoTasi){.yer = vec3_topla(MERKEZ, vec3(r * c, 0.0, r * s)),
                                      .yon = atan2(r * c - azalma * s, -r * s - azalma * c)};
        const double adim = ARALIK / sqrt(r * r + azalma * azalma);
        aci += adim;
        r -= azalma * adim;
    }

    /* Her taş bir sonrakine yaslandığı için hesap ayaktaki ilk taştan geriye gidiyor. */
    *cephe = sayi < 78 ? sayi - 1 : 78;
    for (int i = *cephe - 1; i >= 0; --i) {
        taslar[i].egim = yaslanma_egimi(taslar[i], &taslar[i + 1]);
    }
    return sayi;
}

/* Gökkuşağının renkleri; t 0-1. Dıştaki pembeden başlıyor ki kırmızı, dalganın başına
 * yani kameranın önüne denk gelsin. */
static Vec3 gokkusagi(double t)
{
    const double ton = 6.0 * fmod(0.83 + 0.84 * t, 1.0);
    const Vec3 saf = vec3(fabs(ton - 3.0) - 1.0, 2.0 - fabs(ton - 2.0), 2.0 - fabs(ton - 4.0));
    const Vec3 kirpik = vec3(fmin(fmax(saf.x, 0.0), 1.0), fmin(fmax(saf.y, 0.0), 1.0),
                             fmin(fmax(saf.z, 0.0), 1.0));
    /* Kanal hiç 0 olmuyor: gerçek boyalar her rengi biraz yansıtır, 0 olan kanal dolaylı
     * ışıkta kapkara kalırdı. */
    return vec3_olcekle(vec3_karistir(vec3(1.0, 1.0, 1.0), kirpik, 0.90), 0.78);
}

bool domino_kur(Dekor *dekor)
{
    enum { RENK = 30 };
    *dekor = (Dekor){0};
    DominoTasi taslar[DOMINO_EN_COK];
    int cephe;
    const int sayi = domino_diz(taslar, &cephe);
    for (int i = 0; i < sayi; ++i) {
        const DominoTasi *tas = &taslar[i];
        const Vec3 merkez =
            domino_noktasi(tas, vec3(-DOMINO_KALINLIK / 2.0, DOMINO_BOY / 2.0, 0.0));
        const Vec3 x = domino_noktasi(tas, vec3(DOMINO_KALINLIK / 2.0, 0.0, 0.0));
        const Vec3 y = domino_noktasi(tas, vec3(0.0, DOMINO_BOY / 2.0, 0.0));
        const Vec3 z = domino_noktasi(tas, vec3(0.0, 0.0, DOMINO_EN / 2.0));
        egik_kutu_ekle(&dekor->parcalar[i * RENK / sayi], merkez, vec3_cikar(x, tas->yer),
                       vec3_cikar(y, tas->yer), vec3_cikar(z, tas->yer));
    }
    for (int i = 0; i < RENK; ++i) {
        dekor->malzemeler[i] = malzeme_parlak(gokkusagi((double)i / RENK), 0.06);
    }
    dekor->parca_sayisi = RENK;

    dekor->kure = (SahneKuresi){{vec3_topla(MERKEZ, vec3(0.0, 0.75, 0.0)), 0.75},
                                malzeme_parlak(vec3(0.90, 0.90, 0.90), 0.92)};
    dekor->kure_var = true;
    const Malzeme masa = malzeme_parlak(vec3(0.05, 0.06, 0.09), 0.16);
    dekor->zemin = (SahneDuzlemi){.duzlem = {vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)},
                                  .malzeme_a = masa,
                                  .malzeme_b = masa,
                                  .kare_boyu = 1.0};
    dekor->hava = (Hava){.ufuk = vec3(0.95, 0.72, 0.55),
                         .tepe = vec3(0.20, 0.34, 0.70),
                         .gunes = vec3(1.0, 0.86, 0.68)};
    dekor->gunes_yonu = vec3(-0.80, 0.62, 0.35);
    dekor->gunes_gucu = 1.8;
    dekor->ortam = 0.35;
    dekor->kamera_konumu = vec3(0.6, 2.9, 2.6);
    dekor->kamera_hedefi = vec3(0.1, 0.0, -4.1);
    dekor->kamera_fov = 40.0;
    dekor->poz = -0.45;
    return dekor_tamamla(dekor);
}
