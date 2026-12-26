#ifndef VEC3_H
#define VEC3_H

#include <assert.h>
#include <math.h>
#include <stdbool.h>

/* M_PI standart C'de yok; -std=c17 ile MinGW başlıkları da onu tanımlamıyor. */
static const double PI = 3.14159265358979323846;

/* Nokta, yön ve renk aynı tipi paylaşıyor: üç ayrı tip daha güvenli olurdu ama
 * C'de işlem aşırı yükleme olmadığı için her işlevi üç kez yazmak gerekirdi.
 *
 * double: gölge ve yansıma ışınlarının kendi çıktığı yüzeye çarpma hatası
 * float'ta belirgin biçimde artar.
 *
 * İşlevler static inline ve başlıkta: ayrı bir vec3.c'de olsalardı derleyici
 * (LTO olmadan) piksel başına çok kez yapılan bu çağrıları satır içine alamazdı. */
typedef struct {
    double x, y, z;
} Vec3;

static inline Vec3 vec3(double x, double y, double z)
{
    return (Vec3){x, y, z};
}

static inline Vec3 vec3_topla(Vec3 a, Vec3 b)
{
    return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

static inline Vec3 vec3_cikar(Vec3 a, Vec3 b)
{
    return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

/* Türkçede "skaler çarpım" hem sayıyla çarpmayı hem iç çarpımı anlatabiliyor;
 * adlar bu yüzden olcekle (sonuç vektör) ve nokta (sonuç sayı). */
static inline Vec3 vec3_olcekle(Vec3 a, double s)
{
    return vec3(a.x * s, a.y * s, a.z * s);
}

/* Bileşen bileşen çarpım; yalnızca renkler için anlamlı (ışık * yüzeyin rengi). */
static inline Vec3 vec3_carp(Vec3 a, Vec3 b)
{
    return vec3(a.x * b.x, a.y * b.y, a.z * b.z);
}

/* a + (b - a) * t yerine bu biçim: t = 1'de yuvarlama hatası olmadan tam b verir. */
static inline Vec3 vec3_karistir(Vec3 a, Vec3 b, double t)
{
    return vec3_topla(vec3_olcekle(a, 1.0 - t), vec3_olcekle(b, t));
}

static inline double vec3_nokta(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

/* Sağ el kuralı: x × y = z. Kameranın ve üçgen normallerinin yönü buna bağlı. */
static inline Vec3 vec3_capraz(Vec3 a, Vec3 b)
{
    return vec3(a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x);
}

/* Yalnızca karşılaştırma gereken yerde karekökten kaçınmak için ayrı. */
static inline double vec3_uzunluk_kare(Vec3 a)
{
    return vec3_nokta(a, a);
}

static inline double vec3_uzunluk(Vec3 a)
{
    return sqrt(vec3_uzunluk_kare(a));
}

/* Sıfır vektörün yönü yoktur. Sessizce sıfır döndürmek hatayı siyah piksele
 * çevirip saklardı; NaN ise tüm görüntüye yayılırdı. Yozlaşmış üçgen gibi dış
 * veriden gelebilecek durumlar, buraya ulaşmadan çağıran tarafından elenmeli. */
static inline Vec3 vec3_normalize(Vec3 a)
{
    const double uzunluk = vec3_uzunluk(a);
    assert(uzunluk > 0.0);
    return vec3_olcekle(a, 1.0 / uzunluk);
}

/* gelen yüzeye doğru, sonuç yüzeyden dışarı bakar; normalin hangi yüze baktığı
 * sonucu değiştirmez. Uzunluk korunduğu için birim yön yeniden normalize edilmez. */
static inline Vec3 vec3_yansit(Vec3 gelen, Vec3 birim_normal)
{
    return vec3_cikar(gelen, vec3_olcekle(birim_normal, 2.0 * vec3_nokta(gelen, birim_normal)));
}

/* Snell yasası. birim_normal ışının geldiği tarafa bakmalı; oran, gelinen ortamın
 * kırılma indisinin gidilen ortamınkine bölümüdür (havadan cama 1/1.5).
 * Tam iç yansımada kırılan ışın yoktur: false döner ve *giden değişmez. */
static inline bool vec3_kir(Vec3 gelen, Vec3 birim_normal, double oran, Vec3 *giden)
{
    const double kosinus = -vec3_nokta(gelen, birim_normal);
    const double sinus_kare = oran * oran * (1.0 - kosinus * kosinus);
    if (sinus_kare > 1.0) {
        return false;
    }
    /* Yüzeye paralel bileşen oran kadar ölçeklenir, dik bileşen uzunluğu 1'e
     * tamamlar. Açıların kendisi hiç gerekmediği için ters trigonometri yok. */
    const double dik = oran * kosinus - sqrt(1.0 - sinus_kare);
    *giden = vec3_topla(vec3_olcekle(gelen, oran), vec3_olcekle(birim_normal, dik));
    return true;
}

#endif
