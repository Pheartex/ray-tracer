#ifndef DALGA_H
#define DALGA_H

#include "vec3.h"

/* Su yüzeyinin yansıma için eğilmiş normali (bump mapping, Blinn, 1978). Yüzeyin kendisi
 * düz kalır: dalgayı üçgenlerle kurmak binlerce üçgen isterdi, oysa bu kadar alçak bir
 * dalgada göze görünen yalnızca yansımanın kırılması.
 *
 * birim_normal yatay suyun, ışının geldiği tarafa bakan normali. siddet, dalganın en
 * büyük eğimi (0.02 = her birimde 0.02 yükselme). Yansıyan ışın her zaman suyun üstünde
 * kalır. */
Vec3 dalga_normali(Vec3 birim_normal, Vec3 nokta, Vec3 gelen, double siddet);

#endif
