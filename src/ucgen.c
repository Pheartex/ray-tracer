#include "ucgen.h"

#include <float.h>
#include <math.h>

bool ucgen_kur(Ucgen *ucgen, Vec3 a, Vec3 b, Vec3 c)
{
    const Vec3 dik = vec3_capraz(vec3_cikar(b, a), vec3_cikar(c, a));
    const double kare = vec3_uzunluk_kare(dik);
    /* Üst sınır sonsuzu, ikisi birlikte NaN'ı eler. */
    if (!(kare > 0.0 && kare <= DBL_MAX)) {
        return false;
    }
    *ucgen = (Ucgen){a, b, c, vec3_olcekle(dik, 1.0 / sqrt(kare))};
    return true;
}

/* Işın pq kenarının hangi yanından geçiyor? p ve q ışının kaynağına göre; sonucun
 * işareti yanı, büyüklüğü kaynak, p ve q'nun ışına dik izdüşümünün alanını (4 katı) verir.
 *
 * Aynı değer 2 * capraz(q, p) ile de bulunurdu ama o, uzaktaki küçük üçgende iki dev sayının
 * farkıdır: yuvarlama hatası üçgenin kendisinden büyük çıkar ve ışın çok uzağından geçtiği
 * üçgene çarpmış sayılırdı. Kenarın kendisi (p - q) çarpılınca hata kenarla birlikte küçülür. */
static double kenar_yani(Vec3 p, Vec3 q, Vec3 yon)
{
    return vec3_nokta(yon, vec3_capraz(vec3_cikar(p, q), vec3_topla(p, q)));
}

bool ucgen_kesis(const Ucgen *ucgen, Isin isin, double t_min, double t_max, double *t)
{
    const Vec3 a = vec3_cikar(ucgen->a, isin.kaynak);
    const Vec3 b = vec3_cikar(ucgen->b, isin.kaynak);
    const Vec3 c = vec3_cikar(ucgen->c, isin.kaynak);

    /* Her payın işareti, ışının karşı kenarın hangi yanından geçtiğini söyler. Üçü
     * aynı işaretliyse ışın içeriden geçiyor; işaret, hangi yüzden bakıldığıdır.
     *
     * Yaygın olan Möller-Trumbore yerine bu yöntem seçildi: ortak kenarı komşu üçgen
     * ters sırayla dolaşır ve kenar_yani(c, b), yuvarlama dahil tam olarak
     * -kenar_yani(b, c)'dir. İki komşu kenarın yeri konusunda çelişemez, ışın aralarından
     * sızamaz. Güvence kenar içindir; tam köşeye giden ışın çok seyrek de olsa kaçabilir. */
    const double pay_a = kenar_yani(b, c, isin.yon);
    const double pay_b = kenar_yani(c, a, isin.yon);
    const double pay_c = kenar_yani(a, b, isin.yon);
    const bool icinde = (pay_a >= 0.0 && pay_b >= 0.0 && pay_c >= 0.0) ||
                        (pay_a <= 0.0 && pay_b <= 0.0 && pay_c <= 0.0);

    /* Sıfır toplam: ışın üçgenin düzleminde ilerliyor, yandan bakınca kalınlık yok. */
    const double toplam = pay_a + pay_b + pay_c;
    if (!icinde || toplam == 0.0) {
        return false;
    }

    /* Paylar aynı zamanda çarpma noktasının köşelere göre ağırlıkları (barisentrik
     * koordinatlar). Köşelerin ışın boyunca uzaklıkları bunlarla ortalanınca t çıkar. */
    const double aday = (pay_a * vec3_nokta(a, isin.yon) + pay_b * vec3_nokta(b, isin.yon) +
                         pay_c * vec3_nokta(c, isin.yon)) /
                        toplam;
    if (!(aday > t_min && aday < t_max)) {
        return false;
    }
    *t = aday;
    return true;
}
