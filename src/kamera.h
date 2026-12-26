#ifndef KAMERA_H
#define KAMERA_H

#include "isin.h"
#include "vec3.h"

#include <stdbool.h>

/* sag ve yukari birim vektör değil: görüş alanının yarısı kadar ölçeklenmiş
 * durumdalar. Trigonometri böylece piksel başına değil, bir kez hesaplanır. */
typedef struct {
    Vec3 konum;
    Vec3 ileri;
    Vec3 sag;
    Vec3 yukari;
} Kamera;

/* yukari_ipucu yalnızca kameranın hangi yanının üst olduğunu söyler; bakışa dik
 * ya da birim uzunlukta olması gerekmez.
 * en_boy = genişlik / yükseklik.
 *
 * Kurulamayan durumda false döner ve *kamera değişmez: hedef konumla aynıysa,
 * yukari_ipucu bakışa paralelse ya da dikey_fov_derece (0, 180) dışındaysa. */
bool kamera_kur(Kamera *kamera, Vec3 konum, Vec3 hedef, Vec3 yukari_ipucu,
                double dikey_fov_derece, double en_boy);

/* u soldan sağa, v yukarıdan aşağıya 0-1. v'nin aşağı artması görüntü
 * satırlarının sırasıyla aynı; ters çevirme tek yerde, burada yapılır. */
Isin kamera_isin(const Kamera *kamera, double u, double v);

#endif
