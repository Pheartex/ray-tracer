#include "kontrol.h"
#include "kure.h"

#define TOLERANS 1e-12
#define SINIRSIZ ((double)INFINITY)

/* *t'ye dokunulup dokunulmadığını anlamak için hiçbir testte çıkmayan bir değer. */
#define DOKUNULMADI (-12345.0)

static Isin eksi_z(double x, double y, double z)
{
    return (Isin){vec3(x, y, z), vec3(0.0, 0.0, -1.0)};
}

static void onden_carpma(Kontrol *k)
{
    double t = DOKUNULMADI;
    const Kure birim = {vec3(0.0, 0.0, -5.0), 1.0};
    KONTROL(k, kure_kesis(&birim, eksi_z(0.0, 0.0, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == 4.0);

    /* 3-4-5 üçgeni: ışın merkezin 3 yanından geçiyor, kesişim merkez hizasının
     * 4 önünde. Beklenen değer formülden değil geometriden geliyor. */
    const Kure bes = {vec3(0.0, 3.0, -10.0), 5.0};
    KONTROL(k, kure_kesis(&bes, eksi_z(0.0, 0.0, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == 6.0);

    /* Eksenlere paralel olmayan ışınlarda bulunan nokta yüzeyde olmalı ve
     * kaynağa bakan yarıda kalmalı. */
    const Kure egik = {vec3(2.0, -1.0, -6.0), 1.5};
    const Vec3 kaynak = vec3(-1.0, 3.0, 2.0);
    for (int i = -2; i <= 2; ++i) {
        const Vec3 nisan = vec3_topla(egik.merkez, vec3(0.4 * i, 0.3, -0.2 * i));
        const Isin isin = {kaynak, vec3_normalize(vec3_cikar(nisan, kaynak))};
        KONTROL(k, kure_kesis(&egik, isin, 0.0, SINIRSIZ, &t));
        const Vec3 disari = vec3_cikar(isin_nokta(isin, t), egik.merkez);
        KONTROL_YAKIN(k, vec3_uzunluk(disari), egik.yaricap, TOLERANS);
        KONTROL(k, vec3_nokta(disari, isin.yon) < 0.0);
    }
}

static void iskalama(Kontrol *k)
{
    double t = DOKUNULMADI;
    const Kure kure = {vec3(0.0, 0.0, -5.0), 1.0};
    KONTROL(k, !kure_kesis(&kure, eksi_z(0.0, 2.0, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, !kure_kesis(&kure, eksi_z(-1.5, 0.0, 0.0), 0.0, SINIRSIZ, &t));
    /* Küreyi saran kutunun köşesinden geçiyor ama küreye değmiyor. */
    KONTROL(k, !kure_kesis(&kure, eksi_z(0.8, 0.8, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == DOKUNULMADI);
}

static void teget(Kontrol *k)
{
    double t = DOKUNULMADI;
    const Kure kure = {vec3(0.0, 1.0, -5.0), 1.0};

    /* Bu sayılar ikilik tabanda tam; diskriminant yuvarlanmadan 0 çıkar. */
    KONTROL(k, kure_kesis(&kure, eksi_z(0.0, 0.0, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == 5.0);

    /* Teğetin iki yanı: kıl payı içeride çarpma, kıl payı dışarıda ıskalama. */
    KONTROL(k, kure_kesis(&kure, eksi_z(0.0, 1e-9, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t < 5.0);
    KONTROL(k, !kure_kesis(&kure, eksi_z(0.0, -1e-9, 0.0), 0.0, SINIRSIZ, &t));
}

static void iceriden_cikma(Kontrol *k)
{
    double t = DOKUNULMADI;
    const Kure kure = {vec3(0.0, 0.0, 0.0), 5.0};

    KONTROL(k, kure_kesis(&kure, eksi_z(0.0, 0.0, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == 5.0);

    /* Merkezden kaçık: karşı yüzey ile arkadaki yüzey farklı uzaklıkta, yanlış
     * kökün seçilmesi sonucu değiştirir. */
    KONTROL(k, kure_kesis(&kure, eksi_z(0.0, 0.0, 3.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == 8.0);
    KONTROL(k, kure_kesis(&kure, eksi_z(0.0, 0.0, -3.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == 2.0);
}

static void arkada_kalma(Kontrol *k)
{
    double t = DOKUNULMADI;
    /* Doğru küreyi kesiyor (diskriminant pozitif) ama ışın ters yöne gidiyor. */
    const Kure arkada = {vec3(0.0, 0.0, 5.0), 1.0};
    KONTROL(k, !kure_kesis(&arkada, eksi_z(0.0, 0.0, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, !kure_kesis(&arkada, eksi_z(0.0, 0.5, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == DOKUNULMADI);
}

static void aralik(Kontrol *k)
{
    double t = DOKUNULMADI;
    const Kure kure = {vec3(0.0, 0.0, -5.0), 1.0};
    const Isin isin = eksi_z(0.0, 0.0, 0.0);

    /* Kökler 4 ve 6; uçlar dahil değil. */
    KONTROL(k, !kure_kesis(&kure, isin, 0.0, 4.0, &t));
    KONTROL(k, !kure_kesis(&kure, isin, 6.0, SINIRSIZ, &t));
    KONTROL(k, !kure_kesis(&kure, isin, 4.5, 5.5, &t));
    KONTROL(k, t == DOKUNULMADI);
    KONTROL(k, kure_kesis(&kure, isin, 4.0, SINIRSIZ, &t));
    KONTROL(k, t == 6.0);

    /* Yüzeyden başlayan ışın çıktığı noktayı yeniden bulmamalı: dışarı giden
     * hiçbir şeye çarpmaz, içeri giren karşı yüzeye çarpar. */
    t = DOKUNULMADI;
    KONTROL(k, !kure_kesis(&kure, eksi_z(0.0, 0.0, -6.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == DOKUNULMADI);
    KONTROL(k, kure_kesis(&kure, eksi_z(0.0, 0.0, -4.0), 0.0, SINIRSIZ, &t));
    KONTROL(k, t == 2.0);
}

static void uzak_kure(Kontrol *k)
{
    /* orta² yaklaşık 1e16: double'da komşu iki sayı arası 2 olduğundan, okul
     * formülü (b² - c) yarıçapın karesi olan 1'i göremez. */
    double t = DOKUNULMADI;
    const Kure kure = {vec3(0.0, 0.5, -1e8), 1.0};
    KONTROL(k, kure_kesis(&kure, eksi_z(0.0, 0.0, 0.0), 0.0, SINIRSIZ, &t));
    KONTROL_YAKIN(k, t, 1e8 - sqrt(0.75), 1e-6);
    KONTROL(k, !kure_kesis(&kure, eksi_z(0.0, -0.6, 0.0), 0.0, SINIRSIZ, &t));
}

static void normal(Kontrol *k)
{
    /* Yarıçap 1 değil: bölme unutulursa normal birim uzunlukta çıkmaz. */
    const Kure kure = {vec3(1.0, 2.0, 3.0), 2.0};
    const Vec3 sag = kure_normali(&kure, vec3(3.0, 2.0, 3.0));
    KONTROL(k, sag.x == 1.0 && sag.y == 0.0 && sag.z == 0.0);
    const Vec3 alt = kure_normali(&kure, vec3(1.0, 0.0, 3.0));
    KONTROL(k, alt.x == 0.0 && alt.y == -1.0 && alt.z == 0.0);

    double t = DOKUNULMADI;
    const Isin isin = {vec3(-4.0, 0.0, 9.0), vec3_normalize(vec3(5.0, 2.5, -6.0))};
    KONTROL(k, kure_kesis(&kure, isin, 0.0, SINIRSIZ, &t));
    KONTROL_YAKIN(k, vec3_uzunluk(kure_normali(&kure, isin_nokta(isin, t))), 1.0, TOLERANS);
}

int main(void)
{
    Kontrol k = {0};
    onden_carpma(&k);
    iskalama(&k);
    teget(&k);
    iceriden_cikma(&k);
    arkada_kalma(&k);
    aralik(&k);
    uzak_kure(&k);
    normal(&k);
    return kontrol_bitir(&k, "kure");
}
