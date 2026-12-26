#include "sahne.h"

#include "dalga.h"

#include <math.h>

static Malzeme damali_malzeme(const SahneDuzlemi *zemin, Vec3 nokta)
{
    /* floor yerine (int) kullanılsaydı sıfıra doğru kırpılır, eksenlerin iki
     * yanındaki kareler birleşip çift boy olurdu.
     *
     * y bilerek hesaba katılmıyor: zemin y = -1'deyken bulunan noktalar -1'in kıl
     * payı üstüne ve altına düşer, floor(y) rastgele değişir ve desen benek benek
     * bozulurdu. */
    const double toplam = floor(nokta.x / zemin->kare_boyu) + floor(nokta.z / zemin->kare_boyu);

    /* Düzlem sonsuz olduğu için toplam int'e sığmayabilir; sığmayan double'ı int'e
     * çevirmek tanımsız davranıştır. fmod negatif tekte -1 verir, o yüzden "== 1"
     * değil "!= 0". */
    return fmod(toplam, 2.0) != 0.0 ? zemin->malzeme_b : zemin->malzeme_a;
}

static const Ucgen *model_kesis(const SahneModeli *model, Isin isin, double t_min, double t_max,
                                double *t)
{
    if (model->bvh != NULL) {
        return bvh_kesis(model->bvh, isin, t_min, t_max, t);
    }
    const Ucgen *bulunan = NULL;
    double en_yakin = t_max;
    for (size_t i = 0; i < model->ucgen_sayisi; ++i) {
        if (ucgen_kesis(&model->ucgenler[i], isin, t_min, en_yakin, &en_yakin)) {
            bulunan = &model->ucgenler[i];
            *t = en_yakin;
        }
    }
    return bulunan;
}

static bool model_engel_var(const SahneModeli *model, Isin isin, double t_min, double t_max)
{
    if (model->bvh != NULL) {
        return bvh_engel_var(model->bvh, isin, t_min, t_max);
    }
    double t;
    for (size_t i = 0; i < model->ucgen_sayisi; ++i) {
        if (ucgen_kesis(&model->ucgenler[i], isin, t_min, t_max, &t)) {
            return true;
        }
    }
    return false;
}

bool sahne_kesis(const Sahne *sahne, Isin isin, double t_min, double t_max, Carpma *carpma)
{
    /* Üst sınır her çarpmada daraltılıyor: sonraki nesne ancak daha yakınsa kabul
     * edilir, böylece sonuç nesnelerin sırasına bağlı olmaz. */
    double en_yakin = t_max;
    const SahneKuresi *kure = NULL;
    const SahneDuzlemi *duzlem = NULL;
    const SahneModeli *model = NULL;
    const Ucgen *ucgen = NULL;

    for (size_t i = 0; i < sahne->kure_sayisi; ++i) {
        const SahneKuresi *aday = &sahne->kureler[i];
        if (kure_kesis(&aday->kure, isin, t_min, en_yakin, &en_yakin)) {
            kure = aday;
        }
    }
    for (size_t i = 0; i < sahne->duzlem_sayisi; ++i) {
        const SahneDuzlemi *aday = &sahne->duzlemler[i];
        if (duzlem_kesis(&aday->duzlem, isin, t_min, en_yakin, &en_yakin)) {
            duzlem = aday;
        }
    }
    for (size_t i = 0; i < sahne->model_sayisi; ++i) {
        const SahneModeli *aday = &sahne->modeller[i];
        const Ucgen *bulunan = model_kesis(aday, isin, t_min, en_yakin, &en_yakin);
        if (bulunan != NULL) {
            model = aday;
            ucgen = bulunan;
        }
    }
    if (kure == NULL && duzlem == NULL && model == NULL) {
        return false;
    }

    /* Nokta, normal ve malzeme yalnızca kazanan için hesaplanıyor; her adayda
     * hesaplansa çoğu bir sonraki yakın çarpmada çöpe giderdi. */
    const Vec3 nokta = isin_nokta(isin, en_yakin);
    Vec3 normal;
    Malzeme malzeme;
    /* Sınama sırasının tersi: sonraki türden bir nesne kabul edildiyse öncekilerin
     * hepsinden yakındır. */
    if (model != NULL) {
        normal = ucgen->normal;
        malzeme = model->malzeme;
    } else if (duzlem != NULL) {
        normal = duzlem->duzlem.normal;
        malzeme = damali_malzeme(duzlem, nokta);
    } else {
        normal = kure_normali(&kure->kure, nokta);
        malzeme = kure->malzeme;
    }

    /* Cismin içinden ya da zeminin altından bakılınca normal öbür tarafı gösterir;
     * çevrilmezse görünen yüz arkadaki ışığa göre aydınlanırdı. */
    const bool disaridan = vec3_nokta(normal, isin.yon) <= 0.0;
    if (!disaridan) {
        normal = vec3_olcekle(normal, -1.0);
    }
    Vec3 yansima_normali = normal;
    if (model == NULL && duzlem != NULL && duzlem->dalga > 0.0) {
        yansima_normali = dalga_normali(normal, nokta, isin.yon, duzlem->dalga);
    }
    *carpma = (Carpma){.t = en_yakin,
                       .nokta = nokta,
                       .normal = normal,
                       .yansima_normali = yansima_normali,
                       .disaridan = disaridan,
                       .malzeme = malzeme};
    return true;
}

bool sahne_engel_var(const Sahne *sahne, Isin isin, double t_min, double t_max)
{
    double t;
    for (size_t i = 0; i < sahne->kure_sayisi; ++i) {
        if (kure_kesis(&sahne->kureler[i].kure, isin, t_min, t_max, &t)) {
            return true;
        }
    }
    for (size_t i = 0; i < sahne->duzlem_sayisi; ++i) {
        if (duzlem_kesis(&sahne->duzlemler[i].duzlem, isin, t_min, t_max, &t)) {
            return true;
        }
    }
    for (size_t i = 0; i < sahne->model_sayisi; ++i) {
        if (model_engel_var(&sahne->modeller[i], isin, t_min, t_max)) {
            return true;
        }
    }
    return false;
}

Vec3 gokyuzu_rengi(const Hava *hava, Vec3 birim_yon)
{
    if (hava != NULL) {
        /* Ufka bakınca hava tabakası çok kalındır, biraz yukarıda hızla incelir. Karekök
         * bunu taklit ediyor: renk ufka yakın hızlı, tepeye doğru yavaş değişir. */
        return vec3_karistir(hava->ufuk, hava->tepe, sqrt(fmax(birim_yon.y, 0.0)));
    }
    const Vec3 asagi = vec3(1.0, 1.0, 1.0);
    const Vec3 yukari = vec3(0.5, 0.7, 1.0);

    /* Geçiş piksel satırına değil ışının yönüne bağlı: kamera başını kaldırınca
     * gökyüzü onunla dönmez, yansıyan ışınlar da aynı gökyüzünü görür. */
    const double t = 0.5 * (birim_yon.y + 1.0);
    return vec3_karistir(asagi, yukari, t);
}

Vec3 gunes_isigi(const Sahne *sahne, const Carpma *carpma)
{
    /* Eğik gelen ışık aynı enerjiyi daha geniş alana yayar; birim alana düşen pay
     * açının kosinüsüdür. Güneşe sırtını dönmüş yüzey zaten karanlık olduğu için
     * gölge ışını boşuna atılmaz. */
    const double kosinus = vec3_nokta(carpma->normal, sahne->gunes_yonu);
    if (kosinus <= 0.0) {
        return vec3(0.0, 0.0, 0.0);
    }
    /* Güneş sonsuz uzakta: ışının üst sınırı da sonsuz. */
    const Isin golge_isini = {.kaynak = carpma->nokta, .yon = sahne->gunes_yonu};
    if (sahne_engel_var(sahne, golge_isini, YUZEY_EPSILON, (double)INFINITY)) {
        return vec3(0.0, 0.0, 0.0);
    }
    const Vec3 renk = sahne->hava != NULL ? sahne->hava->gunes : vec3(1.0, 1.0, 1.0);
    return vec3_olcekle(renk, sahne->gunes_gucu * kosinus);
}

double cam_yansimasi(Vec3 gelen, const Carpma *carpma, Vec3 *kirilan)
{
    const double indis = carpma->malzeme.kirilma_indisi;
    const double oran = carpma->disaridan ? 1.0 / indis : indis;
    if (!vec3_kir(gelen, carpma->normal, oran, kirilan)) {
        return 1.0;
    }
    /* oran > 1 ise seyrek ortama geçiliyor; Schlick'in istediği açı o taraftaki. */
    const Vec3 seyrekteki = oran > 1.0 ? *kirilan : gelen;
    return schlick(-vec3_nokta(seyrekteki, carpma->normal), indis);
}

static Vec3 cam_rengi(const Sahne *sahne, Isin isin, const Carpma *carpma, int kalan_sekme)
{
    /* Camın kendi rengi yok; hak bittiyse gösterecek bir şey de yok. */
    if (kalan_sekme <= 0) {
        return vec3(0.0, 0.0, 0.0);
    }

    const Isin yansiyan = {.kaynak = carpma->nokta,
                           .yon = vec3_yansit(isin.yon, carpma->normal)};
    const Vec3 yansiyan_renk = isin_rengi(sahne, yansiyan, kalan_sekme - 1);

    Isin kirilan = {.kaynak = carpma->nokta};
    const double yansiyan_pay = cam_yansimasi(isin.yon, carpma, &kirilan.yon);
    if (yansiyan_pay >= 1.0) {
        return yansiyan_renk;
    }
    const Vec3 kirilan_renk = isin_rengi(sahne, kirilan, kalan_sekme - 1);
    return vec3_karistir(kirilan_renk, yansiyan_renk, yansiyan_pay);
}

Vec3 isin_rengi(const Sahne *sahne, Isin isin, int kalan_sekme)
{
    /* Epsilon yalnızca yansıyan ve kırılan ışına gerekli; kameradan çıkan ışına zararı yok ve
     * ikisini ayırmak fazladan bir parametre isterdi. */
    Carpma carpma;
    if (!sahne_kesis(sahne, isin, YUZEY_EPSILON, (double)INFINITY, &carpma)) {
        return gokyuzu_rengi(sahne->hava, isin.yon);
    }

    if (carpma.malzeme.kirilma_indisi > 0.0) {
        return cam_rengi(sahne, isin, &carpma, kalan_sekme);
    }

    const Vec3 ortam = vec3(sahne->ortam, sahne->ortam, sahne->ortam);
    const Vec3 isik = vec3_topla(ortam, gunes_isigi(sahne, &carpma));
    const Vec3 yerel = vec3_carp(carpma.malzeme.renk, isik);
    const double yansitma = carpma.malzeme.yansitma;
    if (yansitma <= 0.0) {
        return yerel;
    }

    /* Sınıra gelince yansıma siyah sayılıyor: eksik ışık, uydurulmuş ışıktan iyidir.
     * n sekmeden sonra kaybolan pay en çok yansıtma oranlarının çarpımı kadardır. */
    Vec3 yansiyan = vec3(0.0, 0.0, 0.0);
    if (kalan_sekme > 0) {
        const Isin sonraki = {.kaynak = carpma.nokta,
                              .yon = vec3_yansit(isin.yon, carpma.yansima_normali)};
        yansiyan = isin_rengi(sahne, sonraki, kalan_sekme - 1);
    }
    return vec3_karistir(yerel, yansiyan, yansitma);
}
