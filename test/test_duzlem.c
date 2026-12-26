#include "duzlem.h"
#include "kontrol.h"

#define TOLERANS 1e-12
#define SINIRSIZ ((double)INFINITY)
#define DOKUNULMADI (-12345.0)

static const Duzlem ZEMIN = {{0.0, -1.0, 0.0}, {0.0, 1.0, 0.0}};

static void carpma(Kontrol *k)
{
    double t = DOKUNULMADI;
    const Isin asagi = {vec3(2.0, 3.0, -7.0), vec3(0.0, -1.0, 0.0)};
    KONTROL(k, duzlem_kesis(&ZEMIN, asagi, 0.0, SINIRSIZ, &t));
    KONTROL(k, t == 4.0);

    /* 3-4-5 üçgeni: 4 birim alçalmak için eğik ışın 5 birim yol alır. */
    const Isin egik = {vec3(0.0, 3.0, 0.0), vec3(0.6, -0.8, 0.0)};
    KONTROL(k, duzlem_kesis(&ZEMIN, egik, 0.0, SINIRSIZ, &t));
    KONTROL_YAKIN(k, t, 5.0, TOLERANS);

    /* Alttan bakınca da görünür. */
    const Isin alttan = {vec3(0.0, -3.0, 0.0), vec3(0.0, 1.0, 0.0)};
    KONTROL(k, duzlem_kesis(&ZEMIN, alttan, 0.0, SINIRSIZ, &t));
    KONTROL(k, t == 2.0);
}

static void ayni_duzlemin_baska_tanimlari(Kontrol *k)
{
    /* Ters normal ya da düzlemdeki başka bir nokta aynı düzlemi anlatır. */
    const Duzlem ters = {ZEMIN.nokta, vec3(0.0, -1.0, 0.0)};
    const Duzlem baska_nokta = {vec3(40.0, -1.0, -25.0), ZEMIN.normal};
    const Isin egik = {vec3(0.0, 3.0, 0.0), vec3(0.6, -0.8, 0.0)};
    double t = DOKUNULMADI;
    KONTROL(k, duzlem_kesis(&ters, egik, 0.0, SINIRSIZ, &t));
    KONTROL_YAKIN(k, t, 5.0, TOLERANS);
    KONTROL(k, duzlem_kesis(&baska_nokta, egik, 0.0, SINIRSIZ, &t));
    KONTROL_YAKIN(k, t, 5.0, TOLERANS);

    /* Eksenlere paralel olmayan düzlemde bulunan nokta düzlemin üzerinde olmalı. */
    const Duzlem yamuk = {vec3(1.0, 2.0, -6.0), vec3_normalize(vec3(1.0, 2.0, 3.0))};
    const Isin isin = {vec3(0.5, 0.0, 1.0), vec3_normalize(vec3(-0.2, 0.3, -1.0))};
    KONTROL(k, duzlem_kesis(&yamuk, isin, 0.0, SINIRSIZ, &t));
    KONTROL_YAKIN(k, vec3_nokta(vec3_cikar(isin_nokta(isin, t), yamuk.nokta), yamuk.normal), 0.0,
                  TOLERANS);
}

static void iskalama(Kontrol *k)
{
    double t = DOKUNULMADI;
    const Isin yukari = {vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0)};
    const Isin paralel = {vec3(0.0, 0.0, 0.0), vec3(0.0, 0.0, -1.0)};
    const Isin duzlemin_icinde = {vec3(0.0, -1.0, 0.0), vec3(0.0, 0.0, -1.0)};
    KONTROL(k, !duzlem_kesis(&ZEMIN, yukari, 0.0, SINIRSIZ, &t));
    KONTROL(k, !duzlem_kesis(&ZEMIN, paralel, 0.0, SINIRSIZ, &t));
    KONTROL(k, !duzlem_kesis(&ZEMIN, duzlemin_icinde, 0.0, SINIRSIZ, &t));
    KONTROL(k, t == DOKUNULMADI);

    /* Paralele çok yakın ışın ise ıskalamaz: zemin ufka kadar uzanmalı. */
    const Isin ufka = {vec3(0.0, 0.0, 0.0), vec3_normalize(vec3(0.0, -1e-9, -1.0))};
    KONTROL(k, duzlem_kesis(&ZEMIN, ufka, 0.0, SINIRSIZ, &t));
    KONTROL_YAKIN(k, t * 1e-9, 1.0, 1e-6);
}

static void aralik(Kontrol *k)
{
    double t = DOKUNULMADI;
    const Isin asagi = {vec3(0.0, 3.0, 0.0), vec3(0.0, -1.0, 0.0)};
    KONTROL(k, !duzlem_kesis(&ZEMIN, asagi, 0.0, 4.0, &t));
    KONTROL(k, !duzlem_kesis(&ZEMIN, asagi, 4.0, SINIRSIZ, &t));
    KONTROL(k, t == DOKUNULMADI);
    KONTROL(k, duzlem_kesis(&ZEMIN, asagi, 3.9, 4.1, &t));
}

int main(void)
{
    Kontrol k = {0};
    carpma(&k);
    ayni_duzlemin_baska_tanimlari(&k);
    iskalama(&k);
    aralik(&k);
    return kontrol_bitir(&k, "duzlem");
}
