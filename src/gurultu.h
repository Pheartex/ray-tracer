#ifndef GURULTU_H
#define GURULTU_H

/* Yumuşak rastgele yüzey (value noise): tamsayı noktalara rastgele değerler konur, arası
 * yumuşakça doldurulur. Aynı nokta her zaman aynı değeri verir; arazi bu yüzden dosyada
 * saklanmaz, her çalışmada yeniden hesaplanır. Sonuç 0-1 aralığında. */
double gurultu(double x, double z);

/* Her katı bir öncekinden iki kat sık ve yarı yükseklikte beş gürültünün toplamı: büyük
 * tepelerin üstünde küçük tümsekler. Sonuç yine 0-1 aralığında. */
double kat_gurultu(double x, double z);

#endif
