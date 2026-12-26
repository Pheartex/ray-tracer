#ifndef ORNEK_H
#define ORNEK_H

#include "bvh.h"
#include "kamera.h"
#include "obj.h"
#include "sahne.h"

#include <stdbool.h>

/* Programın bütün özelliklerini bir arada gösteren deneme sahnesi: mat, parlak, ayna ve
 * cam küreler, damalı zemin ve dosyadan okunan bir model. */

enum { ORNEK_KURE = 5 };

/* sahne aynı yapının öteki alanlarını gösterir: kurulduktan sonra yapı taşınmamalı ve
 * kopyalanmamalı. */
typedef struct {
    ObjModel yildiz;
    Bvh yildiz_agaci;
    SahneModeli model;
    SahneDuzlemi zemin;
    SahneKuresi kureler[ORNEK_KURE];
    Sahne sahne;
} Ornek;

/* Modeli dosyadan okur; program proje klasöründen çalıştırılmalı. Olmazsa nedenini
 * stderr'e yazar ve false döner. */
bool ornek_kur(Ornek *ornek);

void ornek_birak(Ornek *ornek);

bool ornek_kamerasi(Kamera *kamera, double en_boy);

#endif
