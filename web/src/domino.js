// Domino: programın path tracing'i ziyaretçinin ekran kartında canlı çalışıyor.
// Dizilim ve taşların yaslanma açısı src/domino.c'deki hesabın aynısı.
import { DataTexture, FloatType, GLSL3, HalfFloatType, Matrix3, Matrix4, Mesh, NearestFilter, OrthographicCamera, PlaneGeometry, RGBAFormat, RedFormat, ShaderMaterial, Vector2, Vector3, WebGLRenderTarget } from 'three'
import { PANO } from './glsl.js'
import { gecis, kameraYolu, kis } from './ray.js'

export const GOZ = [0.6, 2.9, 2.6], BAK = [0.1, 0, -4.1], FOV = 40
const M = [0, 0, -5], ARALIK = 0.235, KALIN = 0.085, BOY = 0.62, EN = 0.32
const KURE = [0, 0.75, -5], KURE_R = 0.75, POZ = 2 ** -0.45
const EN_COK = 300, DUGUM = EN_COK * 4, DOKU = 64
const GUNES = Math.atan2(0.35, -0.80), GUNES_Y = 0.62 / Math.hypot(0.8, 0.35)

const YOL = [
  { s: 5, y: GOZ, b: BAK, f: FOV, dur: 1 },
  { s: 6.0, y: GOZ, b: BAK, f: FOV, dur: 1 },
  { s: 6.35, y: [-1.2, 1.35, 1.0], b: [-1.6, 0.35, -1.6], f: 40 },
  { s: 6.7, y: [-5.0, 0.95, -0.9], b: [-2.6, 0.25, -3.4], f: 42 },
  { s: 7.0, y: [-6.2, 1.5, -6.2], b: [-1.8, 0.2, -5.4], f: 40 },
  { s: 7.24, y: [-3.4, 2.4, -9.8], b: [-0.6, 0.4, -5.2], f: 42 },
  { s: 7.46, y: [2.4, 3.0, -9.0], b: [0.1, 0.55, -5.0], f: 42 },
  { s: 7.64, y: [3.7, 2.8, -5.2], b: [0, 0.7, -5], f: 42 },
  { s: 7.82, y: [1.5, 2.3, -2.9], b: KURE, f: 44 },
  { s: 8, y: [0.074, 1.184, -4.350], b: KURE, f: 47 },
]

// --- Dizilim ---

function diz() {
  const taslar = [], azalma = 0.80 / (2 * Math.PI)
  let aci = 3.60, r = 4.3
  while (r > 1.35 && taslar.length < EN_COK) {
    const c = Math.cos(aci), s = Math.sin(aci)
    taslar.push({ x: M[0] + r * c, z: M[2] + r * s, yon: Math.atan2(r * c - azalma * s, -r * s - azalma * c), egim: 0 })
    const adim = ARALIK / Math.hypot(r, azalma)
    aci += adim
    r -= azalma * adim
  }
  return taslar
}

function nokta(t, egim, x, y, z) {
  const c = Math.cos(egim), s = Math.sin(egim), ileri = x * c + y * s, ox = Math.cos(t.yon), oz = Math.sin(t.yon)
  return [t.x + ox * ileri - oz * z, -x * s + y * c, t.z + oz * ileri + ox * z]
}

function uzaklik(t, egim, k) {
  const arka = nokta(k, k.egim, -KALIN, 0, 0)
  const g = nokta(k, k.egim, -1, 0, 0), f = nokta(t, egim, 1, 0, 0)
  g[0] -= k.x; g[2] -= k.z; f[0] -= t.x; f[2] -= t.z
  let az = Infinity
  for (const yan of [-EN / 2, EN / 2]) {
    const u = nokta(t, egim, 0, BOY, yan), a = nokta(k, k.egim, -KALIN, 0, yan)
    az = Math.min(az, (u[0] - arka[0]) * g[0] + (u[1] - arka[1]) * g[1] + (u[2] - arka[2]) * g[2], (a[0] - t.x) * f[0] + a[1] * f[1] + (a[2] - t.z) * f[2])
  }
  return az
}

function yaslan(t, sonraki) {
  let dik = 0, yatik = Math.PI / 2
  for (let i = 0; i < 26; i++) {
    const e = (dik + yatik) / 2
    if (uzaklik(t, e, sonraki) > 0) dik = e; else yatik = e
  }
  return dik
}

function gokkusagi(t) {
  const ton = 6 * ((0.83 + 0.84 * t) % 1), k = (x) => kis(x)
  return [k(Math.abs(ton - 3) - 1), k(2 - Math.abs(ton - 2)), k(2 - Math.abs(ton - 4))].map((x) => (1 + (x - 1) * 0.9) * 0.78)
}

// --- Gölgelendirici ---

const IZLE = /* glsl */`
precision highp float; precision highp int; precision highp sampler2D;
uniform sampler2D uVeri, uEski, uEskiUzak;
uniform mat4 uTers, uOnceki;
uniform vec3 uGoz, uOncekiGoz, uGunesYon;
uniform vec2 uBoy;
uniform int uKare, uPay, uAtla, uDurgun, uSekmeler;
uniform float uTavan, uEnCok, uKapi, uDuz;
uniform mat3 uDonus;
${PANO}
layout(location = 0) out vec4 oRenk;
layout(location = 1) out float oUzak;

const float POZ = ${POZ.toFixed(6)}, EPS = 1e-4;
const vec3 UFUK = vec3(.95, .72, .55), TEPE = vec3(.20, .34, .70), GUNES = vec3(1., .86, .68) * 1.8;
const vec3 KURE = vec3(${KURE.map((x) => x.toFixed(3)).join(',')}); const float R = ${KURE_R.toFixed(3)};
const vec3 YARI = vec3(${[KALIN / 2, BOY / 2, EN / 2].map((x) => x.toFixed(5)).join(',')});

uvec4 tohum;
/* PCG4D (Jarzynski ve Olano, 2020) */
float rng() {
  tohum = tohum * 1664525u + 1013904223u;
  tohum.x += tohum.y * tohum.w; tohum.y += tohum.z * tohum.x; tohum.z += tohum.x * tohum.y; tohum.w += tohum.y * tohum.z;
  tohum ^= tohum >> 16u;
  tohum.x += tohum.y * tohum.w; tohum.y += tohum.z * tohum.x; tohum.z += tohum.x * tohum.y; tohum.w += tohum.y * tohum.z;
  return float(tohum.x >> 8u) / 16777216.;
}

vec4 al(int i) { return texelFetch(uVeri, ivec2(i & ${DOKU - 1}, i >> 6), 0); }
vec3 gok(vec3 d) { return mix(UFUK, TEPE, sqrt(max(d.y, 0.))); }

float kutuya(vec3 az, vec3 cok, vec3 o, vec3 ters, float tMax) {
  vec3 a = (az - o) * ters, b = (cok - o) * ters, k = min(a, b), u = max(a, b);
  float g = max(max(k.x, k.y), max(k.z, 0.)), c = min(min(u.x, u.y), min(u.z, tMax));
  return g <= c ? g : 1e9;
}

/* Kutu ağacında dolaşma; bvh.c ile aynı sıra: önce yakın kutu, sonra bekleyen. */
bool taslar(vec3 o, vec3 d, bool ilki, inout float t, inout vec3 n, inout vec3 renk) {
  int yigin[20]; int bekleyen = 0, dugum = 0; bool var = false;
  vec3 ters = 1. / d;
  if (kutuya(al(${DUGUM}).xyz, al(${DUGUM + 1}).xyz, o, ters, t) > 1e8) return false;
  for (int adim = 0; adim < 160; adim++) {
    vec4 a = al(${DUGUM} + 2 * dugum), b = al(${DUGUM + 1} + 2 * dugum);
    int ilk = int(a.w), sayi = int(b.w);
    if (sayi == 0) {
      float g0 = kutuya(al(${DUGUM} + 2 * ilk).xyz, al(${DUGUM + 1} + 2 * ilk).xyz, o, ters, t);
      float g1 = kutuya(al(${DUGUM + 2} + 2 * ilk).xyz, al(${DUGUM + 3} + 2 * ilk).xyz, o, ters, t);
      if (g0 < 1e8 && g1 < 1e8) { bool k = g0 <= g1; yigin[bekleyen++] = k ? ilk + 1 : ilk; dugum = k ? ilk : ilk + 1; continue; }
      if (g0 < 1e8) { dugum = ilk; continue; }
      if (g1 < 1e8) { dugum = ilk + 1; continue; }
    } else {
      for (int i = ilk; i < ilk + sayi; i++) {
        vec4 m = al(4 * i), x = al(4 * i + 1), y = al(4 * i + 2);
        vec3 z = cross(x.xyz, y.xyz), q = o - m.xyz;
        vec3 oo = vec3(dot(q, x.xyz), dot(q, y.xyz), dot(q, z)), dd = vec3(dot(d, x.xyz), dot(d, y.xyz), dot(d, z));
        vec3 tt = 1. / dd, p = -oo * tt, k = abs(tt) * YARI, g = p - k, c = p + k;
        float tg = max(max(g.x, g.y), g.z), tc = min(min(c.x, c.y), c.z);
        if (tg > tc || tg < EPS || tg >= t) continue;
        if (ilki) return true;
        t = tg; var = true;
        vec3 e = step(g.yzx, g.xyz) * step(g.zxy, g.xyz) * -sign(dd);
        n = normalize(e.x * x.xyz + e.y * y.xyz + e.z * z);
        renk = al(4 * i + 3).rgb;
      }
    }
    if (bekleyen == 0) break;
    dugum = yigin[--bekleyen];
  }
  return var;
}

float kureT(vec3 o, vec3 d) {
  vec3 q = o - KURE; float b = dot(q, d), k = b * b - dot(q, q) + R * R;
  if (k < 0.) return 1e9;
  k = sqrt(k);
  return -b - k > EPS ? -b - k : -b + k > EPS ? -b + k : 1e9;
}

/* 0 gökyüzü, 1 taş, 2 ayna küre, 3 masa */
int carp(vec3 o, vec3 d, out float t, out vec3 n, out vec3 renk, out float yans) {
  t = 1e8; int tur = 0; n = vec3(0., 1., 0.); renk = vec3(0.); yans = 0.;
  float k = kureT(o, d);
  if (k < t) { t = k; tur = 2; n = normalize(o + d * k - KURE); renk = vec3(.9); yans = .92; }
  k = -o.y / d.y;
  if (k > EPS && k < t) { t = k; tur = 3; n = vec3(0., 1., 0.); renk = vec3(.05, .06, .09); yans = .16; }
  if (taslar(o, d, false, t, n, renk)) { tur = 1; yans = .06; }
  return tur;
}

float gunes(vec3 p, vec3 n) {
  float c = dot(n, uGunesYon);
  if (c <= 0.) return 0.;
  if (kureT(p, uGunesYon) < 1e8) return 0.;
  float t = 1e8; vec3 a, b;
  return taslar(p, uGunesYon, true, t, a, b) ? 0. : c;
}

/* yol.c'deki yol_rengi, ilk çarpma dışarıda bulunmuş olarak. */
vec3 yol(vec3 o, vec3 d, int tur, float t, vec3 n, vec3 renk, float yans) {
  vec3 top = vec3(0.), tas = vec3(1.);
  for (int i = 0; ; i++) {
    if (tur == 0) return top + tas * gok(d);
    vec3 p = o + d * t + n * 2e-4;
    if (i == 0 && tur == 2 && uKapi > 0. && rng() < uKapi) return oteki(uDonus * kapiYon(d, KURE - uGoz, R, false, uDuz)) / POZ;
    float kalan = 1. - yans, boya = kalan * max(renk.r, max(renk.g, renk.b)), s = yans + boya;
    if (rng() * s < yans) { tas *= s; d = reflect(d, n); }
    else {
      tas *= renk * kalan * s / boya;
      top += tas * GUNES * gunes(p, n);
      float z = 1. - 2. * rng(), r = sqrt(max(0., 1. - z * z)), a = 6.2831853 * rng();
      d = normalize(n + vec3(r * cos(a), r * sin(a), z) * .9999);
    }
    if (i >= uSekmeler) return top;
    if (i > 2) { float q = min(.95, max(tas.r, max(tas.g, tas.b))); if (rng() > q) return top; tas /= q; }
    o = p;
    tur = carp(o, d, t, n, renk, yans);
  }
}

void main() {
  ivec2 px = ivec2(gl_FragCoord.xy);
  bool sira = ((px.x + px.y * uAtla) % uPay) == uKare % uPay;
  vec4 eski = texelFetch(uEski, px, 0);
  if (uDurgun == 1 && (!sira || eski.a >= uEnCok) && eski.a > 0.) { oRenk = eski; oUzak = texelFetch(uEskiUzak, px, 0).r; return; }

  tohum = uvec4(px, uint(uDurgun == 1 ? int(eski.a) : uKare), 77u);
  rng(); rng();
  vec2 uv = (gl_FragCoord.xy + vec2(rng(), rng()) - .5) / uBoy * 2. - 1.;
  vec4 h = uTers * vec4(uv, 1., 1.);
  vec3 d = normalize(h.xyz / h.w - uGoz), n, renk;
  float t, yans;
  int tur = carp(uGoz, d, t, n, renk, yans);
  t = min(t, 1e4);

  if (uDurgun == 0) {
    /* Kamera kıpırdadı: bu noktanın önceki karede düştüğü piksellerdeki ışık, aynı yüzeye
       aitse saklanıyor. Yoksa her harekette görüntü yeniden kum olurdu. */
    vec3 P = uGoz + d * t;
    vec4 c = uOnceki * vec4(P, 1.);
    vec2 e = (c.xy / c.w * .5 + .5) * uBoy - .5;
    float u = length(P - uOncekiGoz);
    vec4 top = vec4(0.); float ag = 0.;
    if (c.w > 0.) for (int i = 0; i < 4; i++) {
      ivec2 q = ivec2(floor(e)) + ivec2(i & 1, i >> 1);
      if (any(lessThan(q, ivec2(0))) || any(greaterThanEqual(q, ivec2(uBoy)))) continue;
      vec2 f = fract(e);
      float w = (i % 2 == 1 ? f.x : 1. - f.x) * (i > 1 ? f.y : 1. - f.y);
      if (abs(texelFetch(uEskiUzak, q, 0).r - u) > .02 * u + .004) continue;
      top += w * texelFetch(uEski, q, 0); ag += w;
    }
    eski = ag > .05 ? top / ag : vec4(0.);
    /* Aynadaki görüntü yüzeyle birlikte kaymaz; geçmişine az güvenilir. */
    eski.a = min(eski.a, tur == 2 ? min(uTavan, 3.) * (1. - uKapi) : uTavan);
    if (!sira && eski.a >= 1.) { oRenk = eski; oUzak = t; return; }
  }
  vec3 k = min(yol(uGoz, d, tur, t, n, renk, yans), vec3(12.));
  float sayi = floor(eski.a) + 1.;
  oRenk = vec4(mix(eski.rgb, k, 1. / sayi), sayi);
  oUzak = t;
}`

export class Domino {
  constructor(renderer, kalite) {
    this.r = renderer
    this.olcek = kalite.iz
    this.tur = renderer.extensions.has('EXT_color_buffer_float') ? FloatType : HalfFloatType
    this.taslar = diz()
    this.veri = new Float32Array(4 * DOKU * 40)
    this.doku = new DataTexture(this.veri, DOKU, 40, RGBAFormat, FloatType)
    this.doku.minFilter = this.doku.magFilter = NearestFilter
    this.gunesAci = GUNES
    this.cephe = 78
    this.kare = 0
    this.pay = kalite.pay
    this.ornek = 0
    this.enCok = 256
    this.kir = true
    this.dis = new OrthographicCamera(-1, 1, 1, -1, 0, 1)
    const kare = new PlaneGeometry(2, 2)
    const v = 'void main() { gl_Position = vec4(position.xy, 0., 1.); }'
    this.u = {
      uVeri: { value: this.doku }, uEski: { value: null }, uEskiUzak: { value: null }, uTers: { value: new Matrix4() }, uOnceki: { value: new Matrix4() },
      uGoz: { value: new Vector3() }, uOncekiGoz: { value: new Vector3() }, uGunesYon: { value: new Vector3() }, uBoy: { value: new Vector2(1, 1) },
      uKare: { value: 0 }, uPay: { value: 1 }, uAtla: { value: 1 }, uDurgun: { value: 0 }, uSekmeler: { value: kalite.sekme }, uTavan: { value: 16 }, uEnCok: { value: 256 },
      uKapi: { value: 0 }, uDuz: { value: 0 }, uDonus: { value: null }, uPano: { value: null }, uResim: { value: null }, uResimM: { value: null }, uResimAci: { value: null },
    }
    this.izle = new Mesh(kare, new ShaderMaterial({ glslVersion: GLSL3, uniforms: this.u, vertexShader: v, fragmentShader: IZLE, depthTest: false, depthWrite: false }))
    this.su = {
      uAcc: { value: null }, uBoy: this.u.uBoy, uEkran: { value: new Vector2(1, 1) }, uTers: this.u.uTers, uGoz: this.u.uGoz, uPerde: { value: 0 },
      uPano: { value: null }, uResim: { value: null }, uResimM: { value: null }, uResimAci: { value: null },
    }
    this.goster = new Mesh(kare, new ShaderMaterial({
      glslVersion: GLSL3, uniforms: this.su, vertexShader: v, depthTest: false, depthWrite: false,
      fragmentShader: /* glsl */`precision highp float; uniform sampler2D uAcc; uniform vec2 uBoy, uEkran; uniform mat4 uTers; uniform vec3 uGoz; uniform float uPerde; ${PANO}
        out vec4 o;
        vec3 srgb(vec3 c) { c = clamp(c, 0., 1.); return mix(12.92 * c, 1.055 * pow(c, vec3(1. / 2.4)) - .055, step(.0031308, c)); }
        vec3 pik(ivec2 p) { return srgb(texelFetch(uAcc, clamp(p, ivec2(0), ivec2(uBoy) - 1), 0).rgb * ${POZ.toFixed(6)}); }
        void main() {
          vec3 c;
          if (uBoy == uEkran) c = pik(ivec2(gl_FragCoord.xy));
          else {
            vec2 e = gl_FragCoord.xy / uEkran * uBoy - .5, f = fract(e); ivec2 i = ivec2(floor(e));
            c = mix(mix(pik(i), pik(i + ivec2(1, 0)), f.x), mix(pik(i + ivec2(0, 1)), pik(i + ivec2(1, 1)), f.x), f.y);
          }
          if (uPerde > 0.) { vec4 h = uTers * vec4(gl_FragCoord.xy / uEkran * 2. - 1., 1., 1.); c = mix(c, srgb(oteki(normalize(h.xyz / h.w - uGoz))), uPerde); }
          o = vec4(c, 1.);
        }`,
    }))
    this.izle.frustumCulled = this.goster.frustumCulled = false
    this._yerlestir()
    this._gunes()
  }

  /** kendi: domino sahnesinin programdaki görüntüsü; sonraki: aynanın içindeki Kapadokya. */
  resimler(kendi, sonraki) {
    Object.assign(this.su.uPano, { value: kendi.pano }); this.su.uResim.value = kendi.resim; this.su.uResimM.value = kendi.resimM; this.su.uResimAci.value = kendi.resimAci
    this.u.uPano.value = sonraki.pano; this.u.uResim.value = sonraki.resim; this.u.uResimM.value = sonraki.resimM; this.u.uResimAci.value = sonraki.resimAci; this.u.uDonus.value = new Matrix3()
    const son = YOL.at(-1)
    this.kapiSon = new Matrix4().setFromMatrix3(sonraki.donus).multiply(new Matrix4().lookAt(new Vector3(...son.y), new Vector3(...son.b), new Vector3(0, 1, 0)))
    this.kapiYonu = Math.atan2(son.y[0] - KURE[0], son.y[2] - KURE[2])
  }

  /** Aynadaki dünya kameraya göre duruyor (ufuk hep düz, balonlar hep ortada); kürenin çevresinde dönerken biraz kayıyor. */
  _kapiDonusu(kamera) {
    const g = kamera.position, a = Math.atan2(g.x - KURE[0], g.z - KURE[2]) - this.kapiYonu
    const m = new Matrix4().makeRotationY(0.3 * Math.atan2(Math.sin(a), Math.cos(a))).multiply(this.kapiSon)
    this.u.uDonus.value.setFromMatrix4(m.multiply(new Matrix4().extractRotation(kamera.matrixWorldInverse)))
  }

  _gunes() {
    const y = this.u.uGunesYon.value.set(Math.cos(this.gunesAci), GUNES_Y, Math.sin(this.gunesAci)).normalize()
    return y
  }

  gunesCevir(aci) { this.gunesAci += aci; this._gunes(); this.taze = 6; this.ornek = Math.min(this.ornek, 3) }

  /** cephe: dalganın ulaştığı taş, kesirli. */
  devir(cephe) {
    cephe = kis(cephe, 1, this.taslar.length - 1)
    if (Math.abs(cephe - this.cephe) < 0.002) return
    this.cephe = cephe
    this._yerlestir()
    this.taze = 6
    this.ornek = Math.min(this.ornek, 3)
  }

  _yerlestir() {
    const T = this.taslar, on = Math.floor(this.cephe), kesir = this.cephe - on
    for (let i = on; i < T.length; i++) T[i].egim = 0
    if (kesir > 0 && on + 1 < T.length) T[on].egim = yaslan(T[on], T[on + 1]) * kesir * kesir
    for (let i = on - 1; i >= 0; i--) T[i].egim = yaslan(T[i], T[i + 1])
    // Kutular ve ağaç.
    const n = T.length, V = this.veri
    const kutu = T.map((t, i) => {
      const c = nokta(t, t.egim, -KALIN / 2, BOY / 2, 0), x = nokta(t, t.egim, 1, 0, 0), y = nokta(t, t.egim, 0, 1, 0)
      x[0] -= t.x; x[2] -= t.z; y[0] -= t.x; y[2] -= t.z
      const z = [x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]]
      const h = [0, 1, 2].map((k) => Math.abs(x[k]) * KALIN / 2 + Math.abs(y[k]) * BOY / 2 + Math.abs(z[k]) * EN / 2 + 1e-4)
      return { c, x, y, h, renk: gokkusagi(Math.floor(i * 30 / n) / 30) }
    })
    const sira = kutu.map((_, i) => i)
    let son = 1
    const yigin = [[0, 0, n]]
    while (yigin.length) {
      const [d, bas, bit] = yigin.pop(), az = [1e9, 1e9, 1e9], cok = [-1e9, -1e9, -1e9]
      for (let i = bas; i < bit; i++) { const k = kutu[sira[i]]; for (let e = 0; e < 3; e++) { az[e] = Math.min(az[e], k.c[e] - k.h[e]); cok[e] = Math.max(cok[e], k.c[e] + k.h[e]) } }
      const q = 4 * (DUGUM + 2 * d)
      V.set(az, q); V.set(cok, q + 4)
      if (bit - bas <= 2) { V[q + 3] = bas; V[q + 7] = bit - bas; continue }
      const e = cok[0] - az[0] > cok[2] - az[2] ? 0 : 2
      const p = sira.slice(bas, bit).sort((a, b) => kutu[a].c[e] - kutu[b].c[e])
      p.forEach((x, i) => { sira[bas + i] = x })
      const orta = (bas + bit) >> 1
      V[q + 3] = son; V[q + 7] = 0
      yigin.push([son, bas, orta], [son + 1, orta, bit])
      son += 2
    }
    sira.forEach((no, i) => { const k = kutu[no]; V.set(k.c, 16 * i); V.set(k.x, 16 * i + 4); V.set(k.y, 16 * i + 8); V.set(k.renk, 16 * i + 12) })
    this.doku.needsUpdate = true
  }

  boyutla(en, boy) {
    this.ekran = [en, boy]
    this.rt?.forEach((x) => x.dispose())
    const w = Math.round(en * this.olcek), h = Math.round(boy * this.olcek)
    this.rt = [0, 1].map(() => {
      const t = new WebGLRenderTarget(w, h, { count: 2, type: this.tur, format: RGBAFormat, minFilter: NearestFilter, magFilter: NearestFilter, depthBuffer: false })
      t.textures[1].format = RedFormat
      return t
    })
    this.u.uBoy.value.set(w, h)
    this.su.uEkran.value.set(en, boy)
    this.sifirla()
  }

  sifirla() { this.ornek = 0; this.bos = true }

  kamera(s, kamera, dar) { kameraYolu(YOL, s, kamera, dar) }

  /** Çizilecek yeni bir şey yoksa false: ekran kartı boşuna çalışmıyor. */
  ciz(kamera, s) {
    const u = this.u, r = this.r
    kamera.updateMatrixWorld()
    const vp = new Matrix4().multiplyMatrices(kamera.projectionMatrix, kamera.matrixWorldInverse)
    const kapi = gecis(7.5, 7.74, s), duz = gecis(7.6, 7.97, s)
    if (kapi > 0 && this.kapiSon) this._kapiDonusu(kamera)
    const ayni = !this.bos && this.vp && this.vp.elements.every((x, i) => Math.abs(x - vp.elements[i]) < 1e-6) && kapi === u.uKapi.value && duz === u.uDuz.value && !(this.taze > 0)
    u.uKapi.value = kapi; u.uDuz.value = duz
    if (this.taze > 0) this.taze--
    if (this.ornek > this.enCok) this.sifirla()
    if (!ayni || this.ornek < this.enCok) {
      if (this.bos) {
        r.setClearColor(0, 0)
        for (const t of this.rt) { r.setRenderTarget(t); r.clear(true, false, false) }
      }
      const pay = ayni ? this.pay : Math.max(1, Math.round(this.pay / 1.5))
      u.uTers.value.copy(vp).invert(); u.uGoz.value.copy(kamera.position)
      u.uOnceki.value.copy(this.vp ?? vp); u.uOncekiGoz.value.copy(this.oncekiGoz ?? kamera.position)
      u.uDurgun.value = ayni || this.bos ? 1 : 0
      u.uTavan.value = this.taze > 0 ? 3 : 14
      u.uEnCok.value = this.enCok
      u.uKare.value = this.kare++; u.uPay.value = this.bos ? 1 : pay; u.uAtla.value = Math.max(1, Math.round(pay * 0.382))
      const [a, b] = this.rt
      u.uEski.value = a.textures[0]; u.uEskiUzak.value = a.textures[1]
      r.setRenderTarget(b)
      r.render(this.izle, this.dis)
      this.rt = [b, a]
      this.ornek = Math.min(this.enCok, ayni ? this.ornek + 1 / pay : Math.min(this.ornek + 1 / pay, 14))
      this.bos = false
      ;(this.vp ??= new Matrix4()).copy(vp)
      ;(this.oncekiGoz ??= new Vector3()).copy(kamera.position)
      this.calisti = true
    } else this.calisti = false
    this.su.uAcc.value = this.rt[0].textures[0]
    this.su.uPerde.value = 1 - gecis(5.05, 5.16, s)
    r.setRenderTarget(null)
    r.render(this.goster, this.dis)
    return this.calisti
  }
}
