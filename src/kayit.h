#ifndef KAYIT_H
#define KAYIT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Yarım kalan render'ın ara kaydı. Biten satırlar dosyanın sonuna eklenir; bilgisayar
 * ani kapanırsa sonraki çalışma sağlam satırları okuyup kaldığı yerden sürdürür.
 *
 * Ani kapanmadan sonra dosyanın sonu eksik, sıfırlarla dolu ya da bozuk olabilir. Bu
 * yüzden her satırın yanında özeti (hash) duruyor: özeti tutmayan ilk satırda durulur ve
 * çizim oradan, bozuk satırın üstüne yazarak sürer. */

typedef enum {
    KAYIT_TAMAM = 0,
    /* Dosya başka bir ayar ya da sahneyle başlamış; dosyaya dokunulmadı. */
    KAYIT_BASKA_GORUNTU,
    KAYIT_DOSYA_HATASI
} KayitKod;

typedef struct {
    FILE *dosya;
    uint64_t kimlik;
    size_t satir_bayt;
} Kayit;

/* FNV-1a: bozulmayı yakalamaya yeter, kasıtlı değişikliğe karşı koruma sağlamaz.
 * Parça parça hesap için önceki sonuç baslangic olarak verilir. */
uint64_t ozet(const void *veri, size_t boyut, uint64_t baslangic);
extern const uint64_t OZET_BASLANGICI;

/* Kaydı açar, yoksa oluşturur. Sağlam satırları baştan sırayla veri'ye okur ve sayısını
 * *hazir'a yazar. veri, satir_sayisi * satir_bayt bayt olmalı; *hazir'dan sonrası
 * tanımsızdır. kimlik, görüntüyü belirleyen her şeyin özeti: aynı değilse eski satırlar
 * yeni görüntüye karışırdı. */
KayitKod kayit_ac(Kayit *kayit, const char *yol, uint64_t kimlik, size_t satir_bayt,
                  int satir_sayisi, uint8_t *veri, int *hazir);

/* veri görüntünün başını gösterir. [ilk, son) satırları önceki eklemenin hemen
 * arkasından gelmeli. Döndüğünde satırlar diske inmiştir. */
bool kayit_ekle(Kayit *kayit, const uint8_t *veri, int ilk, int son);

/* Kapalı kayıtta da güvenlidir. Dosyayı silmez. */
void kayit_kapat(Kayit *kayit);

#endif
