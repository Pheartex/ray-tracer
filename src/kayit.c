#include "kayit.h"

#include <string.h>

const uint64_t OZET_BASLANGICI = 0xCBF29CE484222325u;

/* Biçim değişirse son rakam artmalı ki eski dosyalar yanlış okunmasın. */
static const char IMZA[8] = {'I', 'S', 'I', 'N', 'K', 'Y', 'T', '1'};

typedef struct {
    char imza[8];
    uint64_t kimlik;
} Baslik;

uint64_t ozet(const void *veri, size_t boyut, uint64_t baslangic)
{
    const uint8_t *bayt = veri;
    uint64_t sonuc = baslangic;
    for (size_t i = 0; i < boyut; ++i) {
        sonuc = (sonuc ^ bayt[i]) * 0x100000001B3u;
    }
    return sonuc;
}

/* Satır numarası da özete giriyor: içeriği sağlam ama yeri yanlış satır kabul edilmez. */
static uint64_t satir_ozeti(const Kayit *kayit, const uint8_t *satir, int y)
{
    uint64_t sonuc = ozet(&kayit->kimlik, sizeof kayit->kimlik, OZET_BASLANGICI);
    sonuc = ozet(&y, sizeof y, sonuc);
    return ozet(satir, kayit->satir_bayt, sonuc);
}

static bool bos_mu(const void *veri, size_t boyut)
{
    const uint8_t *bayt = veri;
    for (size_t i = 0; i < boyut; ++i) {
        if (bayt[i] != 0) {
            return false;
        }
    }
    return true;
}

static KayitKod satirlari_oku(Kayit *kayit, int satir_sayisi, uint8_t *veri, int *hazir)
{
    int y = 0;
    for (; y < satir_sayisi; ++y) {
        uint8_t *satir = veri + (size_t)y * kayit->satir_bayt;
        uint64_t beklenen = 0;
        if (fread(satir, 1, kayit->satir_bayt, kayit->dosya) != kayit->satir_bayt ||
            fread(&beklenen, sizeof beklenen, 1, kayit->dosya) != 1 ||
            beklenen != satir_ozeti(kayit, satir, y)) {
            break;
        }
    }
    /* Okumadan yazmaya geçerken fseek zorunlu. Yazma bozuk satırın üstünden başlıyor. */
    const size_t yer = sizeof(Baslik) + (size_t)y * (kayit->satir_bayt + sizeof(uint64_t));
    if (fseek(kayit->dosya, (long)yer, SEEK_SET) != 0) {
        return KAYIT_DOSYA_HATASI;
    }
    *hazir = y;
    return KAYIT_TAMAM;
}

static KayitKod baslik_yaz(Kayit *kayit)
{
    Baslik baslik = {.kimlik = kayit->kimlik};
    memcpy(baslik.imza, IMZA, sizeof IMZA);
    if (fseek(kayit->dosya, 0, SEEK_SET) != 0 ||
        fwrite(&baslik, sizeof baslik, 1, kayit->dosya) != 1 || fflush(kayit->dosya) != 0) {
        return KAYIT_DOSYA_HATASI;
    }
    return KAYIT_TAMAM;
}

KayitKod kayit_ac(Kayit *kayit, const char *yol, uint64_t kimlik, size_t satir_bayt,
                  int satir_sayisi, uint8_t *veri, int *hazir)
{
    *hazir = 0;
    /* "c": fflush veriyi Windows'un önbelleğinde bırakmaz, diske indirir. Standart fopen
     * kipin sonundaki ek harflere izin verir; tanımayan sistem yok sayar. O olmasa ani
     * kapanmada son saniyelerin satırları kaybolurdu. */
    *kayit = (Kayit){.dosya = fopen(yol, "r+bc"), .kimlik = kimlik, .satir_bayt = satir_bayt};

    KayitKod kod;
    if (kayit->dosya == NULL) {
        kayit->dosya = fopen(yol, "w+bc");
        if (kayit->dosya == NULL) {
            return KAYIT_DOSYA_HATASI;
        }
        kod = baslik_yaz(kayit);
    } else {
        Baslik baslik = {0};
        const size_t okunan = fread(&baslik, 1, sizeof baslik, kayit->dosya);
        if (okunan < sizeof baslik || bos_mu(&baslik, sizeof baslik)) {
            /* Dosya açılır açılmaz kapanma olmuş; kaybedilecek satır yok. */
            kod = baslik_yaz(kayit);
        } else if (memcmp(baslik.imza, IMZA, sizeof IMZA) != 0 || baslik.kimlik != kimlik) {
            kod = KAYIT_BASKA_GORUNTU;
        } else {
            kod = satirlari_oku(kayit, satir_sayisi, veri, hazir);
        }
    }
    if (kod != KAYIT_TAMAM) {
        kayit_kapat(kayit);
    }
    return kod;
}

bool kayit_ekle(Kayit *kayit, const uint8_t *veri, int ilk, int son)
{
    for (int y = ilk; y < son; ++y) {
        const uint8_t *satir = veri + (size_t)y * kayit->satir_bayt;
        const uint64_t deger = satir_ozeti(kayit, satir, y);
        if (fwrite(satir, 1, kayit->satir_bayt, kayit->dosya) != kayit->satir_bayt ||
            fwrite(&deger, sizeof deger, 1, kayit->dosya) != 1) {
            return false;
        }
    }
    return fflush(kayit->dosya) == 0;
}

void kayit_kapat(Kayit *kayit)
{
    if (kayit->dosya != NULL) {
        fclose(kayit->dosya);
        kayit->dosya = NULL;
    }
}
