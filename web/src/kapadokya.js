// Kapadokya: kutu ağacı ve balonların arasından uçuş.
import { Mesh, PlaneGeometry, GLSL3, ShaderMaterial } from 'three'
import { Cizgiler } from './cizgi.js'
import { Dunya } from './dunya.js'
import { ORTAK, PANO } from './glsl.js'
import { gecis, kameraYolu, karis, kis } from './ray.js'

export const GOZ = [0, 1.5, 3.5], BAK = [0, 1.75, -12], FOV = 47
export const KAT = 11

const YOL = [
  { s: 8, y: GOZ, b: BAK, f: FOV, dur: 1 },
  { s: 8.26, y: GOZ, b: BAK, f: FOV, dur: 1 },
  { s: 8.6, y: [-5.6, 6.6, 8.6], b: [-0.6, 2.0, -14], f: 50 },
  { s: 8.95, y: [-6.6, 5.8, 3.0], b: [-1.4, 3.1, -13], f: 47 },
  { s: 9.3, y: [-5.2, 4.6, -1.8], b: [-1.6, 3.6, -12], f: 45 },
  { s: 9.8, y: [-4.0, 3.9, -4.4], b: [-1.9, 4.1, -10.6], f: 42 },
  { s: 10.25, y: [-0.2, 2.4, -4.6], b: [0.6, 3.6, -13], f: 48 },
  { s: 10.7, y: [1.0, 4.4, -9.2], b: [1.4, 4.7, -18], f: 52 },
  { s: 11.1, y: [-1.0, 6.6, -13.2], b: [-0.8, 5.6, -24], f: 54 },
  { s: 11.5, y: [-0.4, 10.2, -12.4], b: [0.2, 4.6, -20], f: 52 },
  { s: 12, y: [2.6, 8.0, -1.6], b: [0.2, 4.3, -16], f: 48 },
]

export class Kapadokya extends Dunya {
  constructor(kalite) {
    super({
      ufuk: [1.30, 0.74, 0.40], tepe: [0.10, 0.28, 0.72], gunes: [1, 0.72, 0.45], gunesYon: [-0.75, 0.42, 0.55], guc: 1.9, poz: -0.55,
      dalga: 0.028, su: [0.03, 0.07, 0.09], suYansima: 0.62, sinir: [[-24, -0.5, -46], [24, 12, -8]], golgeBoy: kalite.golge,
    })
  }

  /** Sahne inene kadar ve aynadan çıkarken programın kendi görüntüsü. */
  perdeKoy({ pano, resim, resimM, resimAci }) {
    this.perdeU = { ...this.u, uPano: { value: pano }, uResim: { value: resim }, uResimM: { value: resimM }, uResimAci: { value: resimAci }, uPerde: { value: 1 } }
    this.perde = new Mesh(new PlaneGeometry(2, 2), new ShaderMaterial({
      glslVersion: GLSL3, uniforms: this.perdeU, transparent: true, depthTest: false, depthWrite: false,
      vertexShader: 'out vec3 vYon; void main() { vYon = transpose(mat3(viewMatrix)) * vec3(position.x / projectionMatrix[0][0], position.y / projectionMatrix[1][1], -1.); gl_Position = vec4(position.xy, 0., 1.); }',
      fragmentShader: `${ORTAK} ${PANO} uniform float uPerde; in vec3 vYon; out vec4 o; void main() { o = vec4(srgb(oteki(normalize(vYon))), uPerde); }`,
    }))
    this.perde.frustumCulled = false
    this.perde.renderOrder = 30
    this.sahne.add(this.perde)
  }

  orguKoy(orgu, renderer) {
    this.orgu = this.orguEkle(orgu, /* glsl */`
      if (vParca < 3 && uHam < .5) {
        /* Tüfün yatay katmanları ve kumlu dokusu; uzaklaştıkça siliniyor. */
        float yakin = smoothstep(26., 5., su);
        vec3 q = vP * 11.; vec2 i = floor(q.xz), f = fract(q.xz); f = f * f * (3. - 2. * f);
        float n = mix(mix(kum(i), kum(i + vec2(1, 0)), f.x), mix(kum(i + vec2(0, 1)), kum(i + 1.), f.x), f.y);
        float kat = sin(vP.y * 9. + n * 1.6 + sin(vP.x * .7) * 1.2) * .5 + sin(vP.y * 23. + n * 2.) * .3;
        float dik = 1. - abs(N.y);
        renk *= 1. + yakin * ((n - .5) * .16 + kat * .09 * dik);
      }`)
    this.golgeCiz(renderer)
  }

  agacKoy(agac) {
    this.agacVeri = agac
    const kenar = (c, i, k, renk, bilgi) => {
      const { az, cok } = k, p = (n) => [n & 1 ? cok[0] : az[0], n & 2 ? cok[1] : az[1], n & 4 ? cok[2] : az[2]]
      for (const [a, b] of [[0, 1], [2, 3], [4, 5], [6, 7], [0, 2], [1, 3], [4, 6], [5, 7], [0, 4], [1, 5], [2, 6], [3, 7]]) c.koy(i++, p(a), p(b), renk, bilgi)
      return i
    }
    // Bütün kutular, kat kat.
    const c = this.kutular = new Cizgiler(agac.kutular.length * 12, `float u = abs(vBilgi.x - uKat); alfa = smoothstep(.75, .1, u) * vBilgi.z;`, { uKat: { value: 0 } }, { depthTest: false })
    let i = 0
    for (const k of agac.kutular) {
      const t = k.kat / KAT
      i = kenar(c, i, k, [karis(1, 1, t), karis(0.82, 0.96, t), karis(0.48, 0.86, t)], [k.kat, k.kat, karis(1, 0.2, t), 0])
    }
    c.tazele()
    c.u.uKalin.value = 1.5
    c.mesh.renderOrder = 18
    this.sahne.add(c.mesh)
    // Işının gerçekten sınadığı kutular, sınandığı sırayla.
    const d = this.sinanan = new Cizgiler(agac.adimlar.length * 12, `if (vBilgi.x > uAdim) discard; alfa = vBilgi.z * mix(1., .35, smoothstep(0., 14., uAdim - vBilgi.x));`, { uAdim: { value: 0 } }, { depthTest: false })
    i = 0
    agac.adimlar.forEach((k, no) => { const girdi = k.kat % 1 === 0; i = kenar(d, i, k, girdi ? [1, 0.86, 0.42] : [0.62, 0.30, 0.24], [no, no, girdi ? 1 : 0.55, 0]) })
    d.tazele()
    d.u.uKalin.value = 2.4
    d.mesh.renderOrder = 19
    this.sahne.add(d.mesh)
    const r = this.isin = new Cizgiler(1, 'if (vT > uT) discard;', { uT: { value: 0 } })
    r.koy(0, agac.goz, agac.hedef, [1, 0.97, 0.86], [0, 1, 0, 0])
    r.tazele()
    r.u.uKalin.value = 4
    r.mesh.renderOrder = 20
    this.sahne.add(r.mesh)
  }

  kamera(s, kamera, dar) { kameraYolu(YOL, s, kamera, dar) }

  gorunur(yansima) {
    for (const x of [this.kutular?.mesh, this.sinanan?.mesh, this.isin?.mesh, this.perde]) if (x) x.visible = !yansima && x.userData.acik !== false
  }

  /** Ekranda yazan kat ve adım sayısı da buradan: yazı ile çizim ayrı düşmesin. */
  guncelle(s, t, ekran) {
    const u = this.u
    u.uZaman.value = t
    if (this.perdeU) {
      this.perdeU.uPerde.value = this.orgu ? 1 - gecis(8.03, 8.16, s) : 1
      this.perde.userData.acik = this.perdeU.uPerde.value > 0
    }
    const agac = gecis(8.24, 8.44, s) * (1 - gecis(9.92, 10.12, s))
    u.uKis.value = karis(1, 0.26, agac)
    if (!this.kutular) return { kat: 0, adim: 0 }
    const kat = kis((s - 8.36) / 0.88) * KAT, adim = kis((s - 9.32) / 0.5) * this.agacVeri.adimlar.length
    this.kutular.u.uKat.value = kat
    this.kutular.u.uAlfa.value = agac * (1 - gecis(9.2, 9.36, s))
    this.sinanan.u.uAdim.value = adim
    this.sinanan.u.uAlfa.value = agac * gecis(9.28, 9.34, s)
    this.isin.u.uT.value = gecis(9.24, 9.8, s)
    this.isin.u.uAlfa.value = agac
    for (const c of [this.kutular, this.sinanan, this.isin]) { c.mesh.userData.acik = c.u.uAlfa.value > 0.004; c.u.uEkran.value.copy(ekran) }
    return { kat: Math.round(kat), adim: Math.round(adim) }
  }
}
