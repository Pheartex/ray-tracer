#include "yol.h"

#include <math.h>
#include <stdbool.h>

Vec3 yarikure_yonu(Vec3 birim_normal, Rng *rng)
{
    /* Normalin ucuna oturtulmuş birim kürenin yüzeyinden düzgün seçilen nokta tam
     * olarak kosinüs dağılımı verir. Normale göre eksen takımı kurmak gerekmiyor. */
    const double z = 1.0 - 2.0 * rng_birim(rng);
    const double yaricap = sqrt(1.0 - z * z);
    const double aci = 2.0 * PI * rng_birim(rng);
    const Vec3 kurede = vec3(yaricap * cos(aci), yaricap * sin(aci), z);

    /* Nokta normalin tam tersine düşerse toplam sıfırdır ve yönü yoktur. */
    const Vec3 toplam = vec3_topla(birim_normal, kurede);
    if (vec3_uzunluk_kare(toplam) < 1e-12) {
        return birim_normal;
    }
    return vec3_normalize(toplam);
}

/* Yansıyan ve kırılan ışının ikisini birden izlemek yerine biri, payıyla orantılı
 * olasılıkla seçilir. Ortalama aynı kalır ama yol dallanmaz; yoksa ışın sayısı her
 * cam çarpmasında ikiye katlanırdı. */
static Vec3 cam_yonu(Vec3 gelen, const Carpma *carpma, Rng *rng)
{
    Vec3 kirilan;
    const double yansiyan_pay = cam_yansimasi(gelen, carpma, &kirilan);
    if (rng_birim(rng) < yansiyan_pay) {
        return vec3_yansit(gelen, carpma->normal);
    }
    return kirilan;
}

/* Parlak yüzeyde yol ya yansır ya boyadan saçılır; true, yansıma demek.
 *
 * Yansıma, yansitma olasılığıyla seçilseydi koyu ve az yansıtan bir zeminde yolların
 * çoğu neredeyse siyah boyaya harcanır, arada bir yansıyan parlak yol da görüntüde
 * kum gibi dururdu. Bunun yerine olasılık, iki yolun taşıyabileceği en çok ışıkla
 * orantılı. Seçilen yolun payı olasılığına bölündüğü için ortalama değişmez. */
static bool yansima_secildi(const Malzeme *malzeme, Vec3 *tasinan, Rng *rng)
{
    if (malzeme->yansitma <= 0.0) {
        return false;
    }
    const Vec3 renk = malzeme->renk;
    const double kalan = 1.0 - malzeme->yansitma;
    const double boya = kalan * fmax(renk.x, fmax(renk.y, renk.z));
    const double toplam = malzeme->yansitma + boya;
    if (rng_birim(rng) * toplam < malzeme->yansitma) {
        *tasinan = vec3_olcekle(*tasinan, toplam);
        return true;
    }
    /* rng_birim 1'den küçük: boya 0 ise hep yansıma seçilir ve buraya gelinmez. */
    *tasinan = vec3_olcekle(*tasinan, kalan * toplam / boya);
    return false;
}

Vec3 yol_rengi(const Sahne *sahne, Isin isin, int sekme, Rng *rng)
{
    Vec3 toplam = vec3(0.0, 0.0, 0.0);
    /* Bu noktada bulunacak ışığın ne kadarının kameraya ulaşacağı. */
    Vec3 tasinan = vec3(1.0, 1.0, 1.0);

    /* Yol dallanmadığı için özyineleme yerine döngü yetiyor. */
    for (int kalan = sekme;; --kalan) {
        Carpma carpma;
        if (!sahne_kesis(sahne, isin, YUZEY_EPSILON, (double)INFINITY, &carpma)) {
            return vec3_topla(toplam, vec3_carp(tasinan, gokyuzu_rengi(sahne->hava, isin.yon)));
        }

        const Malzeme malzeme = carpma.malzeme;
        Vec3 yon;
        if (malzeme.kirilma_indisi > 0.0) {
            yon = cam_yonu(isin.yon, &carpma, rng);
        } else if (yansima_secildi(&malzeme, &tasinan, rng)) {
            yon = vec3_yansit(isin.yon, carpma.yansima_normali);
        } else {
            /* Mat yüzey ışığı kosinüsle orantılı saçar. Yön de aynı dağılımla
             * seçildiği için kosinüs ve pi sadeleşir, geriye yalnızca renk kalır. */
            tasinan = vec3_carp(tasinan, malzeme.renk);

            /* Güneş tek bir yön olduğundan rastgele seçilen yön ona hiç denk gelmez;
             * payı her mat yüzeyde ayrıca, gölge ışınıyla eklenir. Gökyüzü ise
             * yalnızca kaçan ışınlarla geldiği için iki kez sayılmaz. */
            const Vec3 gunes = gunes_isigi(sahne, &carpma);
            toplam = vec3_topla(toplam, vec3_carp(tasinan, gunes));
            yon = yarikure_yonu(carpma.normal, rng);
        }

        if (kalan <= 0) {
            return toplam;
        }
        isin = (Isin){.kaynak = carpma.nokta, .yon = yon};
    }
}
