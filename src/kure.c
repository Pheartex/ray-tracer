#include "kure.h"

#include <math.h>

bool kure_kesis(const Kure *kure, Isin isin, double t_min, double t_max, double *t)
{
    /* |kaynak + t*yon - merkez|² = r² denklemi, yon birim olduğu için
     * t² - 2*orta*t + (|m|² - r²) = 0 biçimine iner (m: kaynaktan merkeze vektör).
     * orta, ışının merkeze en çok yaklaştığı yerdeki t'dir. */
    const Vec3 merkeze = vec3_cikar(kure->merkez, isin.kaynak);
    const double orta = vec3_nokta(merkeze, isin.yon);

    /* Diskriminant orta² - |m|² + r². Bu haliyle uzak kürede iki dev sayının farkı
     * r²'yi yutar. Aynı değer r² - (ışının merkeze uzaklığı)² olarak hesaplanınca
     * büyük sayılar vektör çıkarmada, kareleri alınmadan sadeleşir. */
    const Vec3 sapma = vec3_cikar(merkeze, vec3_olcekle(isin.yon, orta));
    const double diskriminant = kure->yaricap * kure->yaricap - vec3_uzunluk_kare(sapma);

    /* Sıfır, teğet demektir ve çarpma sayılır: iki kök çakışır. */
    if (diskriminant < 0.0) {
        return false;
    }
    const double yarim = sqrt(diskriminant);

    /* Yakın kök geçersizse uzak köke bakılır; içeriden çıkan ışın böyle bulunur.
     * Küre tümüyle arkadaysa iki kök de negatiftir ve ikisi de elenir. */
    const double kokler[2] = {orta - yarim, orta + yarim};
    for (int i = 0; i < 2; ++i) {
        if (kokler[i] > t_min && kokler[i] < t_max) {
            *t = kokler[i];
            return true;
        }
    }
    return false;
}

Vec3 kure_normali(const Kure *kure, Vec3 yuzey_noktasi)
{
    /* Merkezden yüzeye giden vektörün uzunluğu zaten yarıçap; karekök gerekmiyor. */
    return vec3_olcekle(vec3_cikar(yuzey_noktasi, kure->merkez), 1.0 / kure->yaricap);
}
