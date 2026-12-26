#include "dalga.h"

#include <math.h>
#include <stddef.h>

Vec3 dalga_normali(Vec3 birim_normal, Vec3 nokta, Vec3 gelen, double siddet)
{
    /* Payların toplamı 1: dalgalar üst üste gelse de eğim siddet'i aşamaz. Boylar ve yönler
     * birbirinin katı değil, yoksa desen kısa aralıkla tekrar eder ve göze çarpardı. */
    static const struct {
        double yon_derece, boy, faz, pay;
    } DALGALAR[] = {
        {12.0, 1.90, 0.3, 0.30}, {-31.0, 1.13, 2.1, 0.25}, {68.0, 0.71, 4.4, 0.20},
        {-77.0, 0.43, 1.2, 0.15}, {35.0, 0.27, 5.3, 0.10},
    };
    double egim_x = 0.0;
    double egim_z = 0.0;
    for (size_t i = 0; i < sizeof DALGALAR / sizeof DALGALAR[0]; ++i) {
        const double aci = DALGALAR[i].yon_derece * PI / 180.0;
        const double x = sin(aci);
        const double z = cos(aci);
        const double evre =
            2.0 * PI / DALGALAR[i].boy * (x * nokta.x + z * nokta.z) + DALGALAR[i].faz;
        const double egim = siddet * DALGALAR[i].pay * cos(evre);
        egim_x += egim * x;
        egim_z += egim * z;
    }

    /* Suya sıyırarak bakan ışında eğik normal, yansımayı suyun altına gönderebilir. Gerçekte
     * o yamaç öndeki dalganın arkasında kalır ve görünmezdi. Işının suya diklik payı c ise
     * eğimin 0.4c'yi aşmaması yansımanın üstte kalmasına yetiyor:
     * c(1 - e^2) > 2e, çünkü e <= 0.4c iken sol taraf en az 0.84c, sağ taraf en çok 0.8c. */
    const double egim = sqrt(egim_x * egim_x + egim_z * egim_z);
    const double en_cok = 0.4 * -vec3_nokta(gelen, birim_normal);
    const double olcek = egim > en_cok ? en_cok / egim : 1.0;
    return vec3_normalize(
        vec3_cikar(birim_normal, vec3_olcekle(vec3(egim_x, 0.0, egim_z), olcek)));
}
