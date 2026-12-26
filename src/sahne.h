#ifndef SAHNE_H
#define SAHNE_H

#include "bvh.h"
#include "duzlem.h"
#include "isin.h"
#include "kure.h"
#include "malzeme.h"
#include "ucgen.h"
#include "vec3.h"

#include <stdbool.h>
#include <stddef.h>

/* Hesaplanan çarpma noktası yuvarlama yüzünden yüzeyin kıl payı altına düşebilir;
 * oradan güneşe giden ya da yansıyan ışın önce kendi yüzeyine çarpar ve görüntü benek
 * benek bozulur. Bu kadar yakındaki çarpmalar bu yüzden sayılmaz.
 *
 * Değer iki sınırın arasında: yuvarlama hatasından çok büyük, sahnedeki en küçük
 * aralıktan çok küçük. Fazla büyük olsaydı ışık ince aralıklardan sızardı.
 * Mutlak bir sayı olduğu için birkaç birimlik sahnelere göre seçildi. */
static const double YUZEY_EPSILON = 1e-6;

/* Malzeme Kure'nin içinde değil: kesişim hesabı yalnızca geometriye bağlı kalsın. */
typedef struct {
    Kure kure;
    Malzeme malzeme;
} SahneKuresi;

/* Desen dünya x-z eksenlerine göre döşenir, yani yatay zemin için düşünüldü.
 * Tek renkli düzlem isteniyorsa iki malzeme aynı verilir. kare_boyu > 0 olmalı. */
typedef struct {
    Duzlem duzlem;
    Malzeme malzeme_a;
    Malzeme malzeme_b;
    double kare_boyu;
    /* Su için dalganın en büyük eğimi; 0 ise yüzey durgun. Yalnızca yansımayı kırar ve
     * yatay düzlemde anlamlıdır. */
    double dalga;
} SahneDuzlemi;

/* Üçgenlerden oluşan bir cisim. Malzeme üçgen başına değil cisim başına: binlerce
 * üçgende aynı değerleri tekrar tekrar saklamak yalnızca belleği büyütürdü. */
typedef struct {
    const Ucgen *ucgenler;
    size_t ucgen_sayisi;
    /* Aynı üçgenlerden kurulmuş ağaç. NULL ise üçgenler tek tek denenir: sonuç aynıdır,
     * ağacı doğrulamak ve kazancını ölçmek için duruyor. */
    const Bvh *bvh;
    Malzeme malzeme;
} SahneModeli;

/* Günün saati. Üçü bir arada, çünkü birlikte değişirler: güneş alçaldıkça ışığı havada
 * daha uzun yol alır, mavisi göğe dağılır, güneşin kendisi ve ufuk kızarır. */
typedef struct {
    Vec3 ufuk;
    Vec3 tepe;
    /* Güneş ışığının rengi; gücü Sahne'deki gunes_gucu. */
    Vec3 gunes;
} Hava;

/* Dizilerin sahibi çağırandır; Sahne yalnızca onlara bakar, bellek ayırmaz. */
typedef struct {
    const SahneKuresi *kureler;
    size_t kure_sayisi;
    const SahneDuzlemi *duzlemler;
    size_t duzlem_sayisi;
    const SahneModeli *modeller;
    size_t model_sayisi;
    /* Yüzeyden güneşe doğru, birim uzunlukta. Güneş nokta değil yön: çok uzakta
     * olduğu için her noktaya aynı açıyla ve aynı güçte gelir. */
    Vec3 gunes_yonu;
    /* Güneşe dik duran beyaz yüzeyin güneşten aldığı parlaklık. */
    double gunes_gucu;
    /* NULL ise beyaz güneşli açık bir gündüz. */
    const Hava *hava;
    /* Her yüzeye eklenen sabit ışık: dolaylı ışığı hesaplamayan isin_rengi, gölgeler
     * simsiyah olmasın diye bunu kullanır. yol_rengi kullanmaz. */
    double ortam;
} Sahne;

typedef struct {
    double t;
    Vec3 nokta;
    /* Birim uzunlukta ve her zaman ışının geldiği tarafa bakar. */
    Vec3 normal;
    /* Ayna yansımasında kullanılan normal. Dalgalı su dışında normal ile aynı. Ayrı
     * tutuluyor: mat saçılma da eğik normali kullansaydı bazı ışınlar suyun altına kaçardı. */
    Vec3 yansima_normali;
    /* Işın cismin dışından mı geldi? normal hep ışına çevrildiği için bu bilgi
     * kaybolurdu; camda giriş ile çıkışı ayırmak için gerekli. */
    bool disaridan;
    Malzeme malzeme;
} Carpma;

/* t_min < t < t_max aralığındaki en yakın çarpma; yoksa false döner ve
 * *carpma değişmez. */
bool sahne_kesis(const Sahne *sahne, Isin isin, double t_min, double t_max, Carpma *carpma);

/* Aralıkta herhangi bir nesne var mı? Gölge için hangisinin en yakın olduğu
 * önemsiz: ilk bulunanda durur, nokta ve normal hesaplamaz. */
bool sahne_engel_var(const Sahne *sahne, Isin isin, double t_min, double t_max);

/* Çarpma noktasının güneşten doğrudan aldığı ışık; gölgedeyse ya da yüzey güneşe
 * sırtını dönmüşse 0. */
Vec3 gunes_isigi(const Sahne *sahne, const Carpma *carpma);

/* Cam yüzeyde ışığın yansıyan payı. Kalanı *kirilan yönünde geçer; tam iç yansımada
 * 1 döner ve *kirilan değişmez. */
double cam_yansimasi(Vec3 gelen, const Carpma *carpma, Vec3 *kirilan);

/* Hiçbir nesneye çarpmayan ışının rengi. Konuma değil yalnızca yöne bağlı:
 * gökyüzü sonsuz uzakta sayılır. birim_yon birim uzunlukta olmalı. hava NULL olabilir. */
Vec3 gokyuzu_rengi(const Hava *hava, Vec3 birim_yon);

/* Işının gördüğü renk: en yakın yüzeyin aydınlanmış rengi, varsa yansıması ve
 * kırılması; çarpma yoksa gökyüzü. kalan_sekme, ışının en çok kaç kez daha yansıyıp
 * kırılabileceğidir;
 * karşılıklı iki ayna arasında özyineleme ancak böyle biter. */
Vec3 isin_rengi(const Sahne *sahne, Isin isin, int kalan_sekme);

#endif
