#ifndef YOL_H
#define YOL_H

#include "isin.h"
#include "rng.h"
#include "sahne.h"
#include "vec3.h"

/* Işının gördüğü rengin tek örneklik tahmini (path tracing). Tek çağrının sonucu
 * gürültülüdür; doğru değer çok sayıda çağrının ortalamasıdır. sekme, yolun en çok
 * kaç kez yön değiştireceğidir. Sahnenin ortam değeri kullanılmaz: dolaylı ışık
 * sabit bir sayı değil, gerçekten seken ışınlardır. */
Vec3 yol_rengi(const Sahne *sahne, Isin isin, int sekme, Rng *rng);

/* Normalin baktığı yarıkürede, olasılığı normalle yapılan açının kosinüsüyle orantılı
 * rastgele birim yön. */
Vec3 yarikure_yonu(Vec3 birim_normal, Rng *rng);

#endif
