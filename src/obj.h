#ifndef OBJ_H
#define OBJ_H

#include "ucgen.h"
#include "vec3.h"

#include <stddef.h>

typedef enum {
    OBJ_TAMAM = 0,
    OBJ_ACILAMADI,
    OBJ_OKUNAMADI,
    OBJ_BELLEK_YOK,
    OBJ_NUL_BAYTI,
    OBJ_BOZUK_SAYI,
    OBJ_BOZUK_INDIS,
    OBJ_EKSIK_YUZEY,
    OBJ_BOS
} ObjKod;

/* satir 1'den başlar; hata belli bir satırdan kaynaklanmıyorsa 0'dır. */
typedef struct {
    ObjKod kod;
    size_t satir;
} ObjSonuc;

/* Dizinin sahibi bu yapıdır; obj_birak ile bırakılır.
 *
 * Üçgenler köşelerin kendisini taşıyor, OBJ'deki gibi indis değil: bellekte daha çok
 * yer tutar ama her kesişimde köşeleri başka bir dizide aramak gerekmez. */
typedef struct {
    Ucgen *ucgenler;
    size_t ucgen_sayisi;
} ObjModel;

/* Wavefront OBJ'nin geometri kısmını okur: "v" ve "f" satırları. Malzeme, kaplama ve
 * köşe normalleri atlanır; yüzeyler düz görünür.
 *
 * İkiden çok üçgenlik yüzeyler ilk köşeden yelpaze gibi bölünür; bu yalnızca
 * dışbükey çokgende doğrudur. Alanı olmayan üçgenler görünmeyecekleri için atılır.
 *
 * Hata olursa *model boş kalır: yarım okunmuş bir model hiç geri verilmez. */
ObjSonuc obj_oku(const char *yol, ObjModel *model);

/* Dosya yerine bellekteki metni çözer. metin[boyut] NUL olmalı. */
ObjSonuc obj_coz(const char *metin, size_t boyut, ObjModel *model);

/* Modeli olcek kadar büyütüp konum kadar kaydırır. Işın başına dönüşüm yapmak yerine
 * köşeler bir kez taşınıyor. olcek > 0 olmalı; eksi değer yüzeylerin içini dışına
 * çevirirdi. */
void obj_yerlestir(ObjModel *model, double olcek, Vec3 konum);

/* Boş ya da zaten bırakılmış modelde de güvenlidir. */
void obj_birak(ObjModel *model);

const char *obj_kod_metni(ObjKod kod);

#endif
