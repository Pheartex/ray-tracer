#include "duzlem.h"

bool duzlem_kesis(const Duzlem *duzlem, Isin isin, double t_min, double t_max, double *t)
{
    /* Düzleme paralel ışın. Yalnızca tam sıfır eleniyor: neredeyse paralel ışın
     * ufka yakın, çok uzak ama geçerli bir noktaya çarpar; burada bir eşik
     * kullanmak zemini ufuktan önce keserdi. */
    const double yaklasma = vec3_nokta(isin.yon, duzlem->normal);
    if (yaklasma == 0.0) {
        return false;
    }

    const double aday =
        vec3_nokta(vec3_cikar(duzlem->nokta, isin.kaynak), duzlem->normal) / yaklasma;
    if (!(aday > t_min && aday < t_max)) {
        return false;
    }
    *t = aday;
    return true;
}
