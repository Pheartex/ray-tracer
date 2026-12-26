#ifndef DOMINO_H
#define DOMINO_H

#include "dekor.h"
#include "vec3.h"

#include <stdbool.h>

/* Dıştan içe sarılan bir domino dizisi, devrilirken donmuş bir an. Zemin y = 0'da. */

bool domino_kur(Dekor *dekor);

/* Taşın kendi ekseninde x devrildiği yön (ön yüz x = 0'da, arka yüz x = -KALINLIK'ta),
 * y yukarı, z yan. */
static const double DOMINO_KALINLIK = 0.085;
static const double DOMINO_BOY = 0.62;
static const double DOMINO_EN = 0.32;

enum { DOMINO_EN_COK = 400 };

typedef struct {
    /* Devrilirken yerinden kıpırdamayan kenarın, yani ön alt kenarın ortası. */
    Vec3 yer;
    /* Devrildiği yönün x ekseniyle açısı ve öne eğimi; radyan. */
    double yon;
    double egim;
} DominoTasi;

/* Taşın kendi eksenindeki noktanın dünyadaki yeri. */
Vec3 domino_noktasi(const DominoTasi *tas, Vec3 yerel);

/* Taşları dizer, dalganın geçtiklerini devirir ve sayılarını döndürür. *cephe, henüz
 * dokunulmamış ilk taşın sırası. taslar en az DOMINO_EN_COK uzunlukta olmalı. */
int domino_diz(DominoTasi *taslar, int *cephe);

#endif
