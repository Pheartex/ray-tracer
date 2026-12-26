#include "ornek.h"

#include <stdio.h>
#include <string.h>

/* Göreli yol: program proje klasöründen çalıştırılmalı. */
static const char *const MODEL_YOLU = "modeller/yildiz.obj";

/* Sıra bilerek karışık: en yakını seçmek yerine ilk ya da son çarpanı alan bir
 * hata görüntüde hemen belli olur. Sarı ile kırmızı iç içe geçiyor; aralarındaki
 * sınır, derinliğin nesne başına değil piksel başına karşılaştırıldığını gösterir.
 *
 * Renkler doğrusal yansıtma oranı, ekranda görünen değer değil: 0.05 yansıtan
 * koyu kare ekranda yaklaşık 0.25 parlaklıkta görünür.
 *
 * Arkadaki büyük küre neredeyse ayna; ona bakan parlak kırmızı ile ışığı
 * birbirlerine yansıtarak özyinelemenin birden çok sekmesini görünür kılıyorlar. */
static void kureleri_koy(SahneKuresi kureler[ORNEK_KURE])
{
    const SahneKuresi liste[ORNEK_KURE] = {
        {{vec3(0.0, 0.0, -5.0), 1.0}, malzeme_parlak(vec3(0.70, 0.04, 0.04), 0.25)},
        {{vec3(1.8, 0.4, -7.5), 1.4}, malzeme_parlak(vec3(0.80, 0.80, 0.80), 0.90)},
        {{vec3(-1.1, -0.5, -3.8), 0.5}, malzeme_parlak(vec3(0.04, 0.10, 0.70), 0.15)},
        {{vec3(1.0, -0.3, -4.7), 0.7}, malzeme_mat(vec3(0.90, 0.52, 0.04))},
        {{vec3(1.35, -0.5, -3.5), 0.5}, malzeme_cam(1.5)},
    };
    memcpy(kureler, liste, sizeof liste);
}

/* Dosyayı okur, yerine koyar ve ağacını kurar. Ağaç, model yerleştikten sonra
 * kurulmalı: kutular dünya koordinatlarında. */
static bool model_yukle(const char *yol, double olcek, Vec3 konum, ObjModel *model, Bvh *bvh)
{
    const ObjSonuc sonuc = obj_oku(yol, model);
    if (sonuc.kod == OBJ_TAMAM) {
        obj_yerlestir(model, olcek, konum);
        if (bvh_kur(bvh, model->ucgenler, model->ucgen_sayisi)) {
            return true;
        }
        obj_birak(model);
        fprintf(stderr, "HATA: %s: agac icin bellek yetmedi\n", yol);
        return false;
    }
    fprintf(stderr, "HATA: %s", yol);
    if (sonuc.satir > 0) {
        fprintf(stderr, ", satir %zu", sonuc.satir);
    }
    fprintf(stderr, ": %s\n", obj_kod_metni(sonuc.kod));
    return false;
}

bool ornek_kur(Ornek *ornek)
{
    *ornek = (Ornek){0};
    if (!model_yukle(MODEL_YOLU, 1.7, vec3(-2.3, -1.0, -5.6), &ornek->yildiz,
                     &ornek->yildiz_agaci)) {
        return false;
    }
    kureleri_koy(ornek->kureler);
    ornek->zemin = (SahneDuzlemi){
        .duzlem = {vec3(0.0, -1.0, 0.0), vec3(0.0, 1.0, 0.0)},
        .malzeme_a = malzeme_parlak(vec3(0.80, 0.80, 0.80), 0.10),
        .malzeme_b = malzeme_parlak(vec3(0.05, 0.05, 0.06), 0.10),
        .kare_boyu = 1.0,
    };
    ornek->model = (SahneModeli){
        .ucgenler = ornek->yildiz.ucgenler,
        .ucgen_sayisi = ornek->yildiz.ucgen_sayisi,
        .bvh = &ornek->yildiz_agaci,
        .malzeme = malzeme_mat(vec3(0.05, 0.50, 0.32)),
    };
    ornek->sahne = (Sahne){
        .kureler = ornek->kureler,
        .kure_sayisi = ORNEK_KURE,
        .duzlemler = &ornek->zemin,
        .duzlem_sayisi = 1,
        .modeller = &ornek->model,
        .model_sayisi = 1,
        .gunes_yonu = vec3_normalize(vec3(-0.6, 1.0, 0.5)),
        .gunes_gucu = 0.8,
        .ortam = 0.2,
    };
    return true;
}

void ornek_birak(Ornek *ornek)
{
    bvh_birak(&ornek->yildiz_agaci);
    obj_birak(&ornek->yildiz);
    *ornek = (Ornek){0};
}

bool ornek_kamerasi(Kamera *kamera, double en_boy)
{
    return kamera_kur(kamera, vec3(0.0, 0.8, 0.5), vec3(0.2, -0.2, -5.0), vec3(0.0, 1.0, 0.0),
                      50.0, en_boy);
}
