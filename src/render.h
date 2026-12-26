#ifndef RENDER_H
#define RENDER_H

#include "bmp.h"
#include "cizim.h"
#include "kamera.h"
#include "sahne.h"

typedef enum {
    RENDER_BITTI = 0,
    /* satir_siniri doldu; aynı çağrı kaldığı yerden sürer. */
    RENDER_YARIM,
    RENDER_BELLEK_YOK,
    RENDER_BASKA_GORUNTU,
    RENDER_KAYIT_HATASI,
    RENDER_BMP_HATASI
} RenderKod;

/* Görüntüyü parça parça çizip BMP olarak yazar. Biten satırlar "<yol>.yarim" dosyasında
 * saklanır, BMP yazılınca o dosya silinir. Kesintiye uğrayan render, hangi satırda
 * kesilmiş olursa olsun kesintisiz çizilenle bayt bayt aynı çıkar.
 *
 * satir_siniri, bu çağrıda en çok kaç yeni satır çizileceği; 0 ise sınır yok. *hazir'a
 * şimdiye kadar biten satır sayısı yazılır. */
RenderKod render_al(const Sahne *sahne, const Kamera *kamera, const CizimAyari *ayar,
                    const char *yol, int satir_siniri, int *hazir);

const char *render_kod_metni(RenderKod kod);

#endif
