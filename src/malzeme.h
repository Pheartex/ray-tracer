#ifndef MALZEME_H
#define MALZEME_H

#include "vec3.h"

/* yansitma 0-1: görünen rengin ne kadarının yansımadan geldiği. Kalanı yüzeyin
 * kendi renginden gelir; ikisi toplandığı için yüzey aldığından çok ışık vermez.
 *
 * kirilma_indisi 0 ise yüzey opaktır. Değilse camdır: renk ve yansitma kullanılmaz,
 * yansıma oranı açıya göre hesaplanır. Dışarısı hep hava (indis 1) sayılır. */
typedef struct {
    Vec3 renk;
    double yansitma;
    double kirilma_indisi;
} Malzeme;

static inline Malzeme malzeme_mat(Vec3 renk)
{
    return (Malzeme){.renk = renk, .yansitma = 0.0};
}

static inline Malzeme malzeme_parlak(Vec3 renk, double yansitma)
{
    return (Malzeme){.renk = renk, .yansitma = yansitma};
}

static inline Malzeme malzeme_cam(double kirilma_indisi)
{
    return (Malzeme){.kirilma_indisi = kirilma_indisi};
}

/* Schlick yaklaşımı: ışığın yansıyan payı. kosinus, iki ortamdan seyrek olanın
 * (indisi küçük olanın) içindeki açıya ait olmalı. Camdan çıkarken cam içindeki açı
 * kullanılırsa yansıma sınır açıda 1'e ulaşmaz ve tam iç yansımanın başladığı yerde
 * görüntüde sıçrama olur. */
static inline double schlick(double kosinus, double kirilma_indisi)
{
    const double kok = (1.0 - kirilma_indisi) / (1.0 + kirilma_indisi);
    const double dik_yansima = kok * kok;
    const double x = 1.0 - kosinus;
    /* pow yerine çarpım: üs küçük bir tamsayı ve bu işlev her cam çarpmasında çalışır. */
    return dik_yansima + (1.0 - dik_yansima) * x * x * x * x * x;
}

#endif
