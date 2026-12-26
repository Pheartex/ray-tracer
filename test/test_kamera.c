#include "kamera.h"
#include "kontrol.h"

#define TOLERANS 1e-12

static const Vec3 BASLANGIC = {0.0, 0.0, 0.0};
static const Vec3 EKSI_Z = {0.0, 0.0, -1.0};
static const Vec3 ARTI_Y = {0.0, 1.0, 0.0};

static bool yakin(Vec3 a, Vec3 b)
{
    return vec3_uzunluk(vec3_cikar(a, b)) <= TOLERANS;
}

static double aci_derece(Vec3 a, Vec3 b)
{
    return acos(vec3_nokta(a, b)) * 180.0 / PI;
}

static void bakis_yonu(Kontrol *k)
{
    Kamera kamera;
    const Vec3 konum = vec3(3.0, 2.0, 5.0);
    const Vec3 hedef = vec3(-1.0, 0.5, -2.0);
    KONTROL(k, kamera_kur(&kamera, konum, hedef, ARTI_Y, 50.0, 16.0 / 9.0));

    /* Orta ışın hedeften geçmeli ve yon birim olduğu için t mesafeye eşit olmalı. */
    const Isin orta = kamera_isin(&kamera, 0.5, 0.5);
    const double mesafe = vec3_uzunluk(vec3_cikar(hedef, konum));
    KONTROL(k, yakin(isin_nokta(orta, 0.0), konum));
    KONTROL(k, yakin(isin_nokta(orta, mesafe), hedef));

    /* Ufuk yatık olmamalı: sol ve sağ kenarın ortası aynı yükseklikte. */
    KONTROL_YAKIN(k, kamera_isin(&kamera, 0.0, 0.5).yon.y, kamera_isin(&kamera, 1.0, 0.5).yon.y,
                  TOLERANS);

    for (int i = 0; i < 4; ++i) {
        const Isin kose = kamera_isin(&kamera, i % 2, i / 2);
        KONTROL_YAKIN(k, vec3_uzunluk(kose.yon), 1.0, TOLERANS);
    }
}

static void sag_ve_ust(Kontrol *k)
{
    Kamera kamera;
    KONTROL(k, kamera_kur(&kamera, BASLANGIC, EKSI_Z, ARTI_Y, 90.0, 1.0));
    KONTROL(k, kamera_isin(&kamera, 1.0, 0.5).yon.x > 0.0);
    KONTROL(k, kamera_isin(&kamera, 0.0, 0.5).yon.x < 0.0);
    KONTROL(k, kamera_isin(&kamera, 0.5, 0.0).yon.y > 0.0);
    KONTROL(k, kamera_isin(&kamera, 0.5, 1.0).yon.y < 0.0);

    /* Arkaya dönünce sağ taraf -x olur. Yalnızca -z'ye bakan test, sağ yönü
     * sabit +x sayan hatalı bir kamerayı da geçirirdi. */
    KONTROL(k, kamera_kur(&kamera, BASLANGIC, vec3(0.0, 0.0, 1.0), ARTI_Y, 90.0, 1.0));
    KONTROL(k, kamera_isin(&kamera, 1.0, 0.5).yon.x < 0.0);
    KONTROL(k, kamera_isin(&kamera, 0.5, 0.0).yon.y > 0.0);
}

static void gorus_alani(Kontrol *k)
{
    Kamera kamera;

    /* 90 derecede tan(45) = 1: beklenen yönler elle yazılabiliyor. */
    KONTROL(k, kamera_kur(&kamera, BASLANGIC, EKSI_Z, ARTI_Y, 90.0, 2.0));
    KONTROL(k, yakin(kamera_isin(&kamera, 0.5, 0.0).yon,
                     vec3(0.0, 1.0 / sqrt(2.0), -1.0 / sqrt(2.0))));
    KONTROL(k, yakin(kamera_isin(&kamera, 0.0, 0.0).yon,
                     vec3(-2.0 / sqrt(6.0), 1.0 / sqrt(6.0), -1.0 / sqrt(6.0))));

    /* Üst ve alt kenar arasındaki açı, en-boy oranından ve hedefin uzaklığından
     * bağımsız olarak FOV'dur. Hedef bilerek 1 birimden uzakta: tam 1 birimde
     * olsaydı ileri yönün normalize edilmemesi fark edilmezdi. */
    const Vec3 uzak_hedef = vec3(0.0, 0.0, -7.0);
    const double acilar[] = {20.0, 60.0, 120.0};
    const double oranlar[] = {0.5, 1.0, 16.0 / 9.0};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            KONTROL(k, kamera_kur(&kamera, BASLANGIC, uzak_hedef, ARTI_Y, acilar[i], oranlar[j]));
            const Vec3 ust = kamera_isin(&kamera, 0.5, 0.0).yon;
            const Vec3 alt = kamera_isin(&kamera, 0.5, 1.0).yon;
            KONTROL_YAKIN(k, aci_derece(ust, alt), acilar[i], 1e-9);
        }
    }
}

static void yukari_ipucu(Kontrol *k)
{
    Kamera duz;
    Kamera egik;
    const Vec3 hedef = vec3(1.0, -2.0, -4.0);

    /* İpucunun uzunluğu ve bakış yönündeki bileşeni sonucu değiştirmemeli. */
    const Vec3 baska_ipucu = vec3_topla(vec3_olcekle(ARTI_Y, 5.0), vec3_olcekle(hedef, 0.3));
    KONTROL(k, kamera_kur(&duz, BASLANGIC, hedef, ARTI_Y, 60.0, 1.5));
    KONTROL(k, kamera_kur(&egik, BASLANGIC, hedef, baska_ipucu, 60.0, 1.5));
    KONTROL(k, yakin(kamera_isin(&duz, 0.1, 0.2).yon, kamera_isin(&egik, 0.1, 0.2).yon));

    /* Tam aşağı bakmak +y ipucuyla olmaz, başka bir ipucuyla olur. */
    const Vec3 asagi = vec3(0.0, -1.0, 0.0);
    KONTROL(k, !kamera_kur(&duz, BASLANGIC, asagi, ARTI_Y, 60.0, 1.5));
    KONTROL(k, kamera_kur(&duz, BASLANGIC, asagi, EKSI_Z, 60.0, 1.5));
    KONTROL(k, yakin(kamera_isin(&duz, 0.5, 0.5).yon, asagi));
}

static void gecersiz_ayarlar(Kontrol *k)
{
    Kamera kamera;
    KONTROL(k, kamera_kur(&kamera, BASLANGIC, EKSI_Z, ARTI_Y, 60.0, 1.0));
    const Vec3 onceki = kamera_isin(&kamera, 0.2, 0.3).yon;

    KONTROL(k, !kamera_kur(&kamera, EKSI_Z, EKSI_Z, ARTI_Y, 60.0, 1.0));
    KONTROL(k, !kamera_kur(&kamera, BASLANGIC, EKSI_Z, BASLANGIC, 60.0, 1.0));
    KONTROL(k, !kamera_kur(&kamera, BASLANGIC, EKSI_Z, vec3(1e-9, 0.0, 1.0), 60.0, 1.0));
    KONTROL(k, !kamera_kur(&kamera, BASLANGIC, vec3((double)NAN, 0.0, 0.0), ARTI_Y, 60.0, 1.0));

    const double kotu_fov[] = {0.0, -10.0, 180.0, 270.0, (double)NAN};
    for (int i = 0; i < 5; ++i) {
        KONTROL(k, !kamera_kur(&kamera, BASLANGIC, EKSI_Z, ARTI_Y, kotu_fov[i], 1.0));
    }
    const double kotu_oran[] = {0.0, -1.0, (double)NAN, (double)INFINITY};
    for (int i = 0; i < 4; ++i) {
        KONTROL(k, !kamera_kur(&kamera, BASLANGIC, EKSI_Z, ARTI_Y, 60.0, kotu_oran[i]));
    }

    /* Başarısız kurulum, elde çalışan kamerayı bozmamalı. */
    KONTROL(k, yakin(kamera_isin(&kamera, 0.2, 0.3).yon, onceki));
}

int main(void)
{
    Kontrol k = {0};
    bakis_yonu(&k);
    sag_ve_ust(&k);
    gorus_alani(&k);
    yukari_ipucu(&k);
    gecersiz_ayarlar(&k);
    return kontrol_bitir(&k, "kamera");
}
