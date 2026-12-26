#include "kamera.h"

#include <float.h>
#include <math.h>

/* NaN her karşılaştırmada yanlış verdiği için burada elenir. isfinite yerine
 * DBL_MAX: MinGW'nin isfinite makrosu double'ı float'a çevirdiği bir dal içeriyor
 * ve -Wconversion ile uyarı üretiyor. */
static bool pozitif_ve_sonlu(double x)
{
    return x > 0.0 && x <= DBL_MAX;
}

/* vec3_normalize sıfır vektörde assert ile durur. Kamera ayarı ise düzeltilebilir
 * bir girdi hatasıdır; programı durdurmak yerine çağırana bildirilmeli. */
static bool birim_yap(Vec3 a, Vec3 *birim)
{
    if (!pozitif_ve_sonlu(vec3_uzunluk_kare(a))) {
        return false;
    }
    *birim = vec3_normalize(a);
    return true;
}

bool kamera_kur(Kamera *kamera, Vec3 konum, Vec3 hedef, Vec3 yukari_ipucu,
                double dikey_fov_derece, double en_boy)
{
    if (!pozitif_ve_sonlu(dikey_fov_derece) || dikey_fov_derece >= 180.0) {
        return false;
    }
    if (!pozitif_ve_sonlu(en_boy)) {
        return false;
    }

    Vec3 ileri;
    Vec3 ipucu;
    if (!birim_yap(vec3_cikar(hedef, konum), &ileri) || !birim_yap(yukari_ipucu, &ipucu)) {
        return false;
    }

    /* İki birim vektörün çapraz çarpımının uzunluğu aradaki açının sinüsüdür.
     * Tam sıfırla karşılaştırmak yetmez: neredeyse paralelken kalan yalnızca
     * yuvarlama hatasıdır ve kamera rastgele bir yöne yatardı. */
    const double en_kucuk_sinus = 1e-6;
    const Vec3 yana = vec3_capraz(ileri, ipucu);
    if (vec3_uzunluk_kare(yana) < en_kucuk_sinus * en_kucuk_sinus) {
        return false;
    }
    const Vec3 sag = vec3_normalize(yana);
    /* İpucu bakışa dik olmayabilir; gerçek yukarı yön yeniden hesaplanmazsa
     * görüntü yamulurdu. */
    const Vec3 yukari = vec3_capraz(sag, ileri);

    /* Dikey açı sabit, yatay açı en-boy oranından: görüntü genişleyince sahne
     * yakınlaşmaz, yanlardan daha fazlası görünür. */
    const double yari_yukseklik = tan(dikey_fov_derece * PI / 180.0 / 2.0);
    const double yari_genislik = yari_yukseklik * en_boy;

    kamera->konum = konum;
    kamera->ileri = ileri;
    kamera->sag = vec3_olcekle(sag, yari_genislik);
    kamera->yukari = vec3_olcekle(yukari, yari_yukseklik);
    return true;
}

Isin kamera_isin(const Kamera *kamera, double u, double v)
{
    /* Görüntü düzlemi kameradan 1 birim ileride. Açıyı eşit bölmek yerine düzlemi
     * eşit bölmek, düz çizgilerin görüntüde de düz kalmasını sağlar. */
    const Vec3 yatay = vec3_olcekle(kamera->sag, 2.0 * u - 1.0);
    const Vec3 dikey = vec3_olcekle(kamera->yukari, 1.0 - 2.0 * v);
    const Vec3 yon = vec3_topla(kamera->ileri, vec3_topla(yatay, dikey));

    return (Isin){.kaynak = kamera->konum, .yon = vec3_normalize(yon)};
}
