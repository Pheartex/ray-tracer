#ifndef SARNIC_H
#define SARNIC_H

#include "dekor.h"

#include <stdbool.h>

/* Suyun içinde yükselen kemerli sütunlar ve aralarında asılı duran cam küre. Su y = 0'da,
 * kamera orta koridordan -z yönüne bakar. */

enum { SARNIC_TAS = 0, SARNIC_OYMA, SARNIC_ACIK_KEMER, SARNIC_KOYU_KEMER, SARNIC_PARCA };

bool sarnic_kur(Dekor *dekor);

#endif
