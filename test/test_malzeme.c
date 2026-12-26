#include "kontrol.h"
#include "malzeme.h"

/* Havadan cama gelen kutuplanmamış ışık için tam Fresnel denklemi. */
static double fresnel(double kosinus, double indis)
{
    const double icerideki = sqrt(1.0 - (1.0 - kosinus * kosinus) / (indis * indis));
    const double dik = (kosinus - indis * icerideki) / (kosinus + indis * icerideki);
    const double paralel = (indis * kosinus - icerideki) / (indis * kosinus + icerideki);
    return (dik * dik + paralel * paralel) / 2.0;
}

int main(void)
{
    Kontrol k = {0};

    /* Dik bakışta camın %4 yansıttığı bilinen değer; yüzeyi yalayan ışında %100. */
    KONTROL_YAKIN(&k, schlick(1.0, 1.5), 0.04, 1e-12);
    KONTROL_YAKIN(&k, schlick(0.0, 1.5), 1.0, 1e-12);
    KONTROL_YAKIN(&k, schlick(0.5, 1.5), 0.04 + 0.96 / 32.0, 1e-12);

    /* Yaklaşım gerçeğe ne kadar yakın: ölçülen en büyük sapma 85 derecede 0.036. */
    double en_buyuk = 0.0;
    for (int i = 1; i <= 1000; ++i) {
        const double kosinus = i / 1000.0;
        en_buyuk = fmax(en_buyuk, fabs(schlick(kosinus, 1.5) - fresnel(kosinus, 1.5)));
    }
    KONTROL(&k, en_buyuk < 0.04);

    KONTROL(&k, malzeme_mat(vec3(1.0, 1.0, 1.0)).kirilma_indisi == 0.0);
    KONTROL(&k, malzeme_parlak(vec3(1.0, 1.0, 1.0), 0.5).kirilma_indisi == 0.0);
    KONTROL(&k, malzeme_cam(1.5).kirilma_indisi == 1.5);
    return kontrol_bitir(&k, "malzeme");
}
