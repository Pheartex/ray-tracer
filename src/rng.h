#ifndef RNG_H
#define RNG_H

#include <stdint.h>

/* SplitMix64 (Steele, Lea ve Flood, 2014). rand() yerine kendi üretecimiz:
 * rand() gizli bir global durum tutar, dizisi derleyiciden derleyiciye değişir ve
 * birden çok iş parçacığında güvenli değildir. Burada durum çağıranın elinde. */
typedef struct {
    uint64_t durum;
} Rng;

/* Ardışık tohumlar (0, 1, 2...) ilgisiz diziler verir; piksel numarası olduğu gibi
 * tohum olarak kullanılabilir. */
static inline Rng rng_kur(uint64_t tohum)
{
    return (Rng){tohum};
}

static inline uint64_t rng_u64(Rng *rng)
{
    /* İşaretsiz taşma C'de tanımlıdır (mod 2^64) ve algoritma buna dayanır. */
    rng->durum += 0x9E3779B97F4A7C15u;
    uint64_t x = rng->durum;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9u;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBu;
    return x ^ (x >> 31);
}

/* [0, 1): 1 hiç çıkmaz. double 53 bit tuttuğu için üst 53 bit alınıyor; 64 bitin
 * hepsi çevrilseydi en büyük değerler 1'e yuvarlanırdı. */
static inline double rng_birim(Rng *rng)
{
    return (double)(rng_u64(rng) >> 11) * 0x1.0p-53;
}

#endif
