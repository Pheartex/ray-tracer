// Programın C kodundaki formüllerin gölgelendirici karşılıkları (sahne.c, dalga.c, renk.c).

export const ORTAK = /* glsl */`
precision highp float;
uniform vec3 uUfuk, uTepe, uGunes, uGunesYon, uGoz;
uniform float uPoz, uHam, uAyna, uZaman, uSekme, uKis, uBelir;
uniform vec3 uBosluk;

float kum(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }

vec3 gok(vec3 d) { return mix(uUfuk, uTepe, sqrt(max(d.y, 0.))); }

vec3 srgb(vec3 c) {
  c = clamp(c, 0., 1.);
  return mix(12.92 * c, 1.055 * pow(c, vec3(1. / 2.4)) - .055, step(.0031308, c));
}

/* uHam: ışık bir dokuya, olduğu gibi yazılıyor (yansıma, küp); alfa kanalı uzaklık.
   uKis: sahneyi karartan pay; ışın yolları gündüz ışığında görünmezdi. */
vec4 cikti(vec3 c, float uzaklik) {
  if (uHam > .5) return vec4(min(c, vec3(60.)), uzaklik);
  vec3 k = srgb(c * uPoz * uKis);
  return vec4(k + (kum(gl_FragCoord.xy + 7.) - .5) / 255., 1.);
}

/* Yüzey, ekrana örnek örnek iner: görünmeyen pikseller henüz ışın almamış olanlar. */
bool gelmedi() { return uHam < .5 && uBelir < 1. && kum(floor(gl_FragCoord.xy * .5) + 3.) >= uBelir; }
`

export const DALGA = /* glsl */`
uniform float uDalga;
/* dalga.c'deki beş dalga: yön (derece), boy, faz, pay. Buradaki tek fark fazın zamanla kayması. */
const vec4 DALGALAR[5] = vec4[5](vec4(12., 1.90, .3, .30), vec4(-31., 1.13, 2.1, .25), vec4(68., .71, 4.4, .20), vec4(-77., .43, 1.2, .15), vec4(35., .27, 5.3, .10));

/* pikselBoyu: bir pikselin su üstünde kapladığı en. Ondan kısa dalgalar tek tek seçilemez;
   eğimleri normalden düşülüp "kayip" olarak dönüyor ve yansımayı o kadar bulandırıyor. */
vec3 dalgaNormali(vec3 p, vec3 gelen, float pikselBoyu, out float kayip) {
  vec2 e = vec2(0.);
  float yok = 0.;
  for (int i = 0; i < 5; i++) {
    float a = radians(DALGALAR[i].x);
    vec2 yon = vec2(sin(a), cos(a));
    float k = 6.2831853 / DALGALAR[i].y;
    float egim = uDalga * DALGALAR[i].w;
    float kal = exp(-.5 * pow(k * pikselBoyu * .5, 2.));
    e += egim * kal * cos(k * dot(yon, p.xz) + DALGALAR[i].z + uZaman * sqrt(9.8 * k) * .16) * yon;
    yok += .5 * egim * egim * (1. - kal * kal);
  }
  kayip = sqrt(yok);
  float en = .4 * max(-gelen.y, 0.);
  float b = length(e);
  if (b > en) e *= en / b;
  return normalize(vec3(-e.x, 1., -e.y));
}
`

export const GOLGE = /* glsl */`
uniform highp sampler2DShadow uGolge;
uniform mat4 uGolgeM;
uniform vec3 uGolgeAyar; /* doku adımı, normal kayması, derinlik payı */
float golge(vec3 p, vec3 n) {
  vec3 q = (uGolgeM * vec4(p + n * uGolgeAyar.y, 1.)).xyz * .5 + .5;
  if (any(lessThan(q, vec3(0.))) || any(greaterThan(q, vec3(1.)))) return 1.;
  q.z -= uGolgeAyar.z;
  float t = uGolgeAyar.x * .7, s = 0.;
  s += texture(uGolge, q + vec3(-t, -t * .4, 0.));
  s += texture(uGolge, q + vec3(t * .4, -t, 0.));
  s += texture(uGolge, q + vec3(t, t * .4, 0.));
  s += texture(uGolge, q + vec3(-t * .4, t, 0.));
  return s * .25;
}
`

/** Yönü çepeçevre görüntüye çevirir; araclar/site_verisi.c'deki panoyu_yaz ile aynı düzen. */
export const PANO = /* glsl */`
uniform sampler2D uPano, uResim;
uniform mat3 uResimM; /* dünya yönünden programın kendi kamerasına */
uniform vec2 uResimAci;

vec3 dogrusal(vec3 c) { return mix(c / 12.92, pow((c + .055) / 1.055, vec3(2.4)), step(.04045, c)); }

/* Sıradaki sahne, dünya yönünde ne görünüyorsa. Programın 256 örnekli görüntüsünün içine düşen
   yönde o görüntü, dışında çepeçevre olan. İkisi de aynı noktadan çizildiği için dikiş yok. */
vec3 oteki(vec3 d) {
  vec2 uv = vec2(atan(d.x, -d.z) / 6.2831853 + .5, .5 + asin(clamp(d.y, -1., 1.)) / 3.14159265);
  vec3 p = textureLod(uPano, uv, 0.).rgb;
  vec3 k = uResimM * d;
  if (k.z > .05) {
    vec2 q = k.xy / k.z / uResimAci;
    float ic = smoothstep(1., .96, max(abs(q.x), abs(q.y)));
    if (ic > 0.) p = mix(p, textureLod(uResim, q * .5 + .5, 0.).rgb, ic);
  }
  return dogrusal(p);
}

/* Kürenin içindeki dünyaya bakış yönü. V: gözden küreye giden yön, W: kürenin ortasına giden vektör.
   Merceğin (camsa) ya da aynanın açtığı geniş açı korunuyor ama görüntü baş aşağı değil; öyle olsaydı
   küreye girerken ters dönmesi gerekirdi. duz 1 olunca yön V'nin kendisi: küre camdan bir pencere. */
vec3 kapiYon(vec3 V, vec3 W, float r, bool camsa, float duz) {
  float D = length(W); vec3 A = W / D, e = V - dot(V, A) * A;
  float s = length(e); if (s < 1e-5) return A;
  float x = min(s * D / r, 1.), a = asin(min(s, 1.));
  float b = camsa ? 2. * (asin(x) - asin(x / 1.5)) : 2. * asin(x);
  b = mix(b, a, duz);
  return cos(b) * A + sin(b) * e / s;
}
`
