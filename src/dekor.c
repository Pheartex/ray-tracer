#include "dekor.h"

#include <assert.h>

bool dekor_tamamla(Dekor *dekor)
{
    assert(dekor->parca_sayisi <= DEKOR_EN_COK_PARCA);
    for (int i = 0; i < dekor->parca_sayisi; ++i) {
        UcgenDizisi *parca = &dekor->parcalar[i];
        if (parca->bellek_yok || !bvh_kur(&dekor->agaclar[i], parca->ucgenler, parca->sayi)) {
            dekor_birak(dekor);
            return false;
        }
        dekor->modeller[i] = (SahneModeli){.ucgenler = parca->ucgenler,
                                           .ucgen_sayisi = parca->sayi,
                                           .bvh = &dekor->agaclar[i],
                                           .malzeme = dekor->malzemeler[i]};
    }
    dekor->sahne = (Sahne){.kureler = &dekor->kure,
                           .kure_sayisi = dekor->kure_var ? 1 : 0,
                           .duzlemler = &dekor->zemin,
                           .duzlem_sayisi = 1,
                           .modeller = dekor->modeller,
                           .model_sayisi = (size_t)dekor->parca_sayisi,
                           .gunes_yonu = vec3_normalize(dekor->gunes_yonu),
                           .gunes_gucu = dekor->gunes_gucu,
                           .hava = &dekor->hava,
                           .ortam = dekor->ortam};
    return true;
}

void dekor_birak(Dekor *dekor)
{
    for (int i = 0; i < DEKOR_EN_COK_PARCA; ++i) {
        bvh_birak(&dekor->agaclar[i]);
        ucgen_dizisi_birak(&dekor->parcalar[i]);
    }
    *dekor = (Dekor){0};
}

bool dekor_kamerasi(const Dekor *dekor, Kamera *kamera, double en_boy)
{
    return kamera_kur(kamera, dekor->kamera_konumu, dekor->kamera_hedefi, vec3(0.0, 1.0, 0.0),
                      dekor->kamera_fov, en_boy);
}
