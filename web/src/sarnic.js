// Sarnıç: ışınların gözden çıkışı, ışın yolları, seken ışık ve cam küre.
import {
  BufferAttribute, BufferGeometry, CubeCamera, DoubleSide, GLSL3, HalfFloatType, LinearFilter, Mesh, MeshBasicMaterial, PlaneGeometry, Points, RGBAFormat,
  ShaderMaterial, SphereGeometry, Vector3, WebGLCubeRenderTarget,
} from 'three'
import { Agac } from './bvh.js'
import { Cizgiler } from './cizgi.js'
import { Dunya } from './dunya.js'
import { ORTAK, PANO } from './glsl.js'
import { gecis, kameraYolu, karis, kis } from './ray.js'

export const GOZ = [0, 1.55, 3.4], BAK = [0, 2.75, -10], FOV = 48
const KURE = [0, 1.5, -4.5], R = 0.95, IZGARA = [64, 36], IZGARA_UZAK = 1.5

const YOL = [
  { s: 0, y: GOZ, b: BAK, f: FOV, dur: 1 },
  { s: 0.3, y: GOZ, b: BAK, f: FOV, dur: 1 },
  { s: 0.75, y: [2.2, 2.6, 7.4], b: [0, 2.4, -6], f: 46 },
  { s: 1.2, y: [8.6, 4.6, 6.4], b: [-0.2, 1.9, -1.6], f: 42, dy: [9.5, 6.4, 9.5] },
  { s: 1.62, y: [10.6, 6.2, 0.6], b: [-0.6, 1.9, -5.4], f: 42, dy: [13.5, 8.4, 1.6] },
  { s: 2.05, y: [5.2, 4.4, 2.6], b: [-0.6, 1.8, -5.6], f: 46 },
  { s: 2.5, y: [2.9, 2.5, 1.6], b: [-0.7, 1.75, -6.4], f: 48 },
  { s: 2.95, y: [1.7, 1.9, 0.4], b: [-1.1, 1.8, -8], f: 50 },
  { s: 3.35, y: [-2.9, 1.5, -1.2], b: [-0.6, 2.35, -10.5], f: 54 },
  { s: 3.75, y: [-3.3, 1.35, -3.4], b: [0.2, 2.5, -13], f: 56 },
  { s: 4.1, y: [-1.6, 1.6, 1.2], b: [0, 1.55, -5.4], f: 48 },
  { s: 4.45, y: [-0.35, 1.52, 0.1], b: [0, 1.5, -5], f: 46 },
  { s: 4.7, y: [0, 1.5, -1.6], b: [0, 1.5, -5], f: 44 },
  { s: 5, y: [0, 1.5, -3.5], b: [0, 1.5, -5], f: 40 },
]

const TUR_RENK = { 1: [1.0, 0.62, 0.30], 2: [0.55, 0.86, 1.0], 3: [0.80, 1.0, 0.86], 4: [1.0, 0.93, 0.74] }

export class Sarnic extends Dunya {
  constructor(kalite) {
    super({
      ufuk: [1.20, 0.78, 0.48], tepe: [0.12, 0.30, 0.68], gunes: [1, 0.78, 0.52], gunesYon: [0.80, 0.55, 0.28], guc: 2.2, poz: -0.75,
      dalga: 0.012, su: [0.02, 0.07, 0.07], suYansima: 0.60, sinir: [[-5.5, -0.7, -42.8], [5.5, 6.6, -2.3]], golgeBoy: kalite.golge,
    })
    this.kup = [0, 1].map(() => new WebGLCubeRenderTarget(kalite.kup, { type: HalfFloatType, format: RGBAFormat, minFilter: LinearFilter, magFilter: LinearFilter }))
    this.u.uBosluk.value.setRGB(0.052, 0.028, 0.030)
    this.giris = 0 // açılışta ışınların yolculuğu, 0-1
  }

  isinKoy(isin, resim) {
    // Işınlar: gözden çıkıp çarptıkları yere konuyorlar.
    const g = new BufferGeometry()
    g.setAttribute('aKose', new BufferAttribute(isin.konum, 4, false))
    g.setAttribute('aBir', new BufferAttribute(isin.bir, 4, true))
    g.setAttribute('aCok', new BufferAttribute(isin.cok, 4, true))
    g.setDrawRange(0, isin.n)
    const yari = Math.tan(FOV * Math.PI / 360)
    this.nokta = {
      uCikis: { value: 0 }, uTemiz: { value: 0 }, uKalan: { value: 1 },
      uAz: { value: new Vector3(...isin.az) }, uBoy: { value: new Vector3(...isin.boy) }, uKaynak: { value: new Vector3(...GOZ) },
      uTane: { value: Math.sqrt(4 * yari * yari * 16 / 9 / isin.n) * 1.35 }, uOdak: { value: 1 },
    }
    this.noktalar = new Points(g, new ShaderMaterial({
      glslVersion: GLSL3, uniforms: { ...this.u, ...this.nokta },
      vertexShader: /* glsl */`
        in vec4 aKose, aBir, aCok;
        uniform vec3 uAz, uBoy, uKaynak; uniform float uCikis, uTemiz, uTane, uOdak;
        out vec3 vRenk; out float vSira;
        float r(float n) { return fract(sin(n * 12.9898) * 43758.5453); }
        void main() {
          vec3 P = uAz + uBoy * aKose.xyz / 65535.;
          float i = float(gl_VertexID), a = r(i), b = r(i + .5);
          vec3 yol = P - uKaynak; float u = length(yol);
          /* Hepsi aynı hızda gidiyor: yakındaki yüzey önce, uzaktaki sonra görünüyor. */
          float t = clamp((uCikis * 74. - a * 16.) / u, 0., 1.);
          vec3 q = uKaynak + yol * t;
          gl_Position = projectionMatrix * viewMatrix * vec4(q, 1.);
          vRenk = mix(aBir.rgb, aCok.rgb, step(b, uTemiz));
          vSira = b;
          float boy = uTane * u * uOdak / max(gl_Position.w, .05);
          gl_PointSize = t >= 1. ? clamp(boy, 1., 26.) : t > 0. ? 2. : 0.;
          if (t <= 0.) gl_Position = vec4(2., 2., 2., 1.);
          if (t < 1.) vRenk = mix(vRenk, vec3(1., .9, .7), .5);
        }`,
      fragmentShader: `${ORTAK} in vec3 vRenk; in float vSira; uniform float uKalan; out vec4 o; void main() { if (vSira > uKalan) discard; o = vec4(vRenk, 1.); }`,
    }))
    this.noktalar.frustumCulled = false
    this.noktalar.renderOrder = -2
    this.sahne.add(this.noktalar)

    this._izgara(resim)
    this._gozIsinlari(isin)
    this._yollar(isin.yollar)
  }

  /** Gözün önündeki görüntü: her pikselden bir ışın geçiyor. */
  _izgara(resim) {
    const yari = Math.tan(FOV * Math.PI / 360) * IZGARA_UZAK
    this.izgaraU = { uResim: { value: resim }, uDolu: { value: 0 }, uVar: { value: 0 } }
    const m = new Mesh(new PlaneGeometry(yari * 2 * 16 / 9, yari * 2), new ShaderMaterial({
      glslVersion: GLSL3, uniforms: this.izgaraU, transparent: true, side: DoubleSide, depthWrite: false,
      vertexShader: 'out vec2 vUv; void main() { vUv = uv; gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.); }',
      fragmentShader: `precision highp float; in vec2 vUv; uniform sampler2D uResim; uniform float uDolu, uVar; out vec4 o;
        float kum(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
        void main() {
          vec2 h = vUv * vec2(${IZGARA.map((x) => x.toFixed(1))}), i = floor(h), f = abs(fract(h) - .5), w = fwidth(h);
          float ic = smoothstep(.46 + w.x, .46 - w.x, f.x) * smoothstep(.46 + w.y, .46 - w.y, f.y);
          float dolu = step(kum(i + 11.), uDolu);
          vec3 c = mix(vec3(.16, .11, .10), textureLod(uResim, (i + .5) / vec2(${IZGARA.map((x) => x.toFixed(1))}), 2.).rgb, dolu);
          o = vec4(c, (dolu > .5 ? ic : ic * .55) * uVar);
        }`,
    }))
    m.position.set(...GOZ)
    m.lookAt(...BAK)
    m.rotateY(Math.PI)
    m.translateZ(-IZGARA_UZAK)
    m.renderOrder = 20
    this.izgara = m
    this.sahne.add(m)
  }

  _gozIsinlari(isin) {
    const c = this.gozIsin = new Cizgiler(420, `float d = uT - vBilgi.w * .45; float t = clamp(d / .4, 0., 1.);
      if (vT > t) discard; alfa = .5 + .5 * smoothstep(.12, 0., t - vT) * step(t, .999);`, { uT: { value: 0 } })
    c.u.uKalin.value = 1.3
    for (let i = 0; i < 420; i++) {
      const j = (i * 7919) % isin.n
      const p = [0, 1, 2].map((k) => isin.az[k] + isin.boy[k] * isin.konum[4 * j + k] / 65535)
      const r = [0, 1, 2].map((k) => karis(isin.cok[4 * j + k] / 255, 1, 0.25))
      c.koy(i, GOZ, p, r, [0, 1, 0, (i * 0.618) % 1])
    }
    c.tazele()
    c.mesh.renderOrder = 19
    this.sahne.add(c.mesh)
  }

  _yollar(hepsi) {
    // Dört yoldan biri cama nişan almıştı (site_verisi.c); hepsi çizilince küreye giden demet her şeyi örtüyor.
    const yollar = hepsi.filter((_, i) => i % 4 || i % 16 === 0)
    const kapasite = yollar.reduce((n, y) => n + y.length - 1, 0)
    const c = this.yolCizgi = new Cizgiler(kapasite, `float bas = uT * 30. - vBilgi.w * 14.;
      if (vT > bas) discard;
      /* Yol belirdikten sonra üstünde ışık akmaya devam ediyor. */
      float akis = smoothstep(.88, 1., fract((vT - uAn * 5.) / 11. + vBilgi.w * 7.));
      alfa = mix(.30 + .70 * akis, 1., exp(-(bas - vT) * .55)) * vBilgi.z; renk = mix(renk, vec3(1.), .35 * akis);`, { uT: { value: 0 }, uAn: { value: 0 } }, { depthTest: true })
    c.u.uKalin.value = 1.7
    let n = 0
    yollar.forEach((yol, i) => {
      let t = 0, kalan = 1
      for (let k = 1; k < yol.length; k++) {
        const a = yol[k - 1].yer, b = yol[k].yer, u = Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2])
        const tur = k === 1 ? 4 : yol[k - 1].tur & 7
        c.koy(n++, a, b, TUR_RENK[tur] ?? TUR_RENK[1], [t, t + u, k === 1 ? 0.55 : kalan, (i * 0.618) % 1])
        t += u
        kalan *= (yol[k].tur & 7) === 1 ? 0.62 : 0.86
      }
    })
    c.tazele()
    c.mesh.renderOrder = 18
    this.sahne.add(c.mesh)

    // Ziyaretçinin attığı ışınlar.
    const k = this.kendi = new Cizgiler(24 * 12, `float bas = (uT - vBilgi.w) * 16.; if (vT > bas) discard; alfa = 1.; renk = mix(renk, vec3(1.), .55 * exp(-(bas - vT) * .8));`, { uT: { value: 0 } }, { depthTest: false })
    k.u.uKalin.value = 4
    k.mesh.renderOrder = 21
    this.kendiSira = 0
    this.sahne.add(k.mesh)
  }

  orguKoy(orgu, renderer, pano) {
    this.orgu = this.orguEkle(orgu, /* glsl */`
      /* Taşın dişi: yakından bakınca keski izi ve gözenek. Uzakta pikselden küçük kalınca siliniyor. */
      float yakin = smoothstep(9., 1.5, su);
      if (yakin > 0. && uHam < .5) {
        vec3 q = vP * 34.; vec3 i = floor(q), f = fract(q); f = f * f * (3. - 2. * f);
        #define H(o) kum((i + o).xy + (i + o).z * 17.)
        float n = mix(mix(mix(H(vec3(0,0,0)), H(vec3(1,0,0)), f.x), mix(H(vec3(0,1,0)), H(vec3(1,1,0)), f.x), f.y), mix(mix(H(vec3(0,0,1)), H(vec3(1,0,1)), f.x), mix(H(vec3(0,1,1)), H(vec3(1,1,1)), f.x), f.y), f.z);
        renk *= 1. + (n - .5) * .22 * yakin;
        N = normalize(N + (n - .5) * .10 * yakin * vec3(.6, .8, -.5));
      }`)
    this.orguVeri = orgu
    this._kure(pano)
    this.golgeCiz(renderer)
    this._kupCiz(renderer)
  }

  _kure({ pano, resim, resimM, resimAci, donus }) {
    this.kureU = {
      uKureM: { value: new Vector3(...KURE) }, uKureR: { value: R }, uCevre: { value: null }, uKapi: { value: 0 }, uDuz: { value: 0 }, uDonus: { value: donus },
      uPano: { value: pano }, uResim: { value: resim }, uResimM: { value: resimM }, uResimAci: { value: resimAci }, uOtekiPoz: { value: 1 },
    }
    this.kure = new Mesh(new SphereGeometry(R, 128, 96), new ShaderMaterial({
      glslVersion: GLSL3, uniforms: { ...this.u, ...this.kureU },
      vertexShader: 'out vec3 vP; uniform vec3 uKureM; uniform float uAyna; void main() { vP = position + uKureM; gl_Position = projectionMatrix * viewMatrix * vec4(vP.x, vP.y * uAyna, vP.z, 1.); }',
      side: DoubleSide,
      fragmentShader: /* glsl */`${ORTAK} ${PANO}
        uniform vec3 uKureM; uniform float uKureR, uKapi, uDuz; uniform samplerCube uCevre; uniform mat3 uDonus;
        in vec3 vP; out vec4 o;
        /* Küpün alfası uzaklık: P'den D yönünde giden ışının çarptığı yer adım adım bulunuyor. */
        vec3 cevre(vec3 P, vec3 D) {
          float t = texture(uCevre, D).a;
          for (int i = 0; i < 5; i++) { vec3 q = P + D * t - uKureM; t = clamp(t + texture(uCevre, q).a - length(q), .05, 400.); }
          return texture(uCevre, P + D * t - uKureM).rgb;
        }
        float schlick(float c) { float k = 1. - c; return .04 + .96 * k * k * k * k * k; }
        void main() {
          if (gelmedi()) discard;
          vec3 V = normalize(vP - uGoz), N = normalize(vP - uKureM);
          if (dot(N, V) > 0.) discard;
          vec3 icte = refract(V, N, 1. / 1.5);
          vec3 P2 = vP - 2. * uKureR * dot(icte, N) * icte;
          vec3 N2 = normalize(P2 - uKureM);
          vec3 cikan = refract(icte, -N2, 1.5);
          float F = schlick(max(-dot(V, N), 0.));
          vec3 gecen = cevre(P2, cikan) * (1. - schlick(max(dot(cikan, N2), 0.)));
          vec3 c = mix(gecen, cevre(vP, reflect(V, N)), F) * smoothstep(1., 1.6, uSekme);
          if (uKapi > 0. && uHam < .5) {
            /* Kapı: yaklaştıkça camın içindeki dünya sıradaki sahne oluyor. Yaklaşırken bükülme de
               azalıyor ki camdan geçerken görüntü sıçramasın. */
            vec3 d = uDonus * kapiYon(V, uKureM - uGoz, uKureR, true, uDuz);
            vec3 b = oteki(d) / uPoz;
            float pay = mix(F, 0., uDuz);
            b = mix(b, cevre(vP, reflect(V, N)), pay);
            if (kum(floor(gl_FragCoord.xy * .5) + 9.) < uKapi) c = b;
          }
          o = cikti(c, length(vP - uGoz));
        }`,
    }))
    this.kure.position.set(0, 0, 0)
    this.kure.frustumCulled = false
    this.sahne.add(this.kure)
    const g = new Mesh(this.kure.geometry, new MeshBasicMaterial({ colorWrite: false }))
    g.position.set(...KURE)
    this.golgeSahnesi.add(g)
  }

  /** Cam kürenin gördükleri: önce ayna dünya, sonra onu suda yansıtan asıl dünya. */
  _kupCiz(renderer) {
    const u = this.u, m = u.uKupM.value.set(...KURE)
    const gizli = [this.kure, this.noktalar, this.izgara, this.gozIsin?.mesh, this.yolCizgi?.mesh, this.kendi?.mesh].filter(Boolean)
    const eski = gizli.map((x) => x.visible)
    gizli.forEach((x) => { x.visible = false })
    u.uHam.value = 1; u.uSekme.value = 2; u.uBelir.value = 1
    const kam = new CubeCamera(0.05, 6000, this.kup[0])
    kam.position.copy(m)
    this.sahne.add(kam)
    this.su.visible = false
    u.uAyna.value = -1; u.uGoz.value.copy(m).setY(-m.y)
    kam.update(renderer, this.sahne)
    u.uAyna.value = 1; u.uGoz.value.copy(m); u.uKup.value = this.kup[0].texture; u.uKupta.value = 1
    this.su.visible = true
    kam.renderTarget = this.kup[1]
    kam.update(renderer, this.sahne)
    this.sahne.remove(kam)
    u.uHam.value = 0; u.uKupta.value = 0; u.uKup.value = null
    this.kureU.uCevre.value = this.kup[1].texture
    gizli.forEach((x, i) => { x.visible = eski[i] })
    this.kup[0].dispose()
  }

  kamera(s, kamera, dar) { kameraYolu(YOL, s, kamera, dar) }

  gorunur(yansima) {
    for (const x of [this.noktalar, this.izgara, this.gozIsin?.mesh, this.yolCizgi?.mesh, this.kendi?.mesh]) if (x) x.visible = !yansima && x.userData.acik !== false
  }

  /** s: kaydırma konumu; t: saniye; giris: açılış animasyonu 0-1. */
  guncelle(s, t, giris, ekran, odakPx) {
    const u = this.u
    u.uZaman.value = t
    const disari = gecis(0.34, 0.8, s) * (1 - gecis(1.78, 2.1, s))
    const kapali = !this.orgu
    u.uBelir.value = kapali ? 0 : Math.min(gecis(0.62, 1, giris), 1 - disari)
    const yol = gecis(1.95, 2.2, s) * (1 - gecis(2.86, 3.08, s))
    u.uKis.value = karis(1, 0.2, yol)
    // 0, 1 ve 8 sekme: her birinde durup bakacak kadar bekliyor.
    u.uSekme.value = s < 3 ? 2 - 2 * gecis(2.9, 3.12, s) : gecis(3.26, 3.36, s) + gecis(3.56, 3.68, s)
    if (s >= 3 && s < 3.12) u.uSekme.value = 2 - 2 * gecis(2.9, 3.12, s)

    const n = this.nokta
    if (n) {
      n.uCikis.value = giris * 1.75
      n.uTemiz.value = gecis(0.5, 0.95, giris)
      n.uOdak.value = odakPx
      this.noktalar.userData.acik = u.uBelir.value < 0.999
      n.uKalan.value = 1
      this.izgaraU.uVar.value = gecis(0.62, 0.9, s) * (1 - gecis(1.86, 2.04, s))
      this.izgaraU.uDolu.value = gecis(1.12, 1.62, s) * 1.001
      this.izgara.userData.acik = this.izgaraU.uVar.value > 0.004
      this.gozIsin.u.uT.value = kis((s - 0.86) / 0.62)
      this.gozIsin.u.uAlfa.value = 1 - gecis(1.8, 2, s)
      this.gozIsin.mesh.userData.acik = s > 0.86 && s < 2
      this.yolCizgi.u.uT.value = Math.max(0, (s - 2.02) / 0.5) * 1.5
      this.yolCizgi.u.uAlfa.value = yol
      this.yolCizgi.u.uAn.value = t
      this.yolCizgi.mesh.userData.acik = yol > 0.004
      this.kendi.u.uT.value = t
      this.kendi.u.uAlfa.value = gecis(1.95, 2.1, s) * (1 - gecis(3.02, 3.14, s))
      this.kendi.mesh.userData.acik = this.kendi.u.uAlfa.value > 0.004
      for (const c of [this.gozIsin, this.yolCizgi, this.kendi]) c.u.uEkran.value.copy(ekran)
    }
    if (this.kureU) {
      this.kureU.uKapi.value = gecis(4.3, 4.62, s)
      this.kureU.uDuz.value = gecis(4.62, 4.97, s)
    }
  }

  // --- Ziyaretçinin ışını: program ne yapıyorsa aynısı, tek ışın için ---

  agacKur() { this.agac ??= new Agac(this.orguVeri) }

  isinAt(o, d, t, cizgiBasi = o) {
    this.agacKur()
    const uz = (a) => Math.hypot(...a), nok = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
    const bir = (a) => { const n = uz(a); return a.map((x) => x / n) }
    const yans = (v, n) => { const k = 2 * nok(v, n); return v.map((x, i) => x - k * n[i]) }
    const yarikure = (n) => { const z = 1 - 2 * Math.random(), r = Math.sqrt(1 - z * z), a = 2 * Math.PI * Math.random(); return bir([n[0] + r * Math.cos(a), n[1] + r * Math.sin(a), n[2] + z]) }
    const adlar = [], yerler = [cizgiBasi], turler = [4]
    for (let sekme = 0; sekme < 9; sekme++) {
      let tt = Infinity, ne = null
      const m = this.agac.kesis(o, d)
      if (m) { tt = m.t; ne = 'tas' }
      if (d[1] < 0 && -o[1] / d[1] > 1e-4 && -o[1] / d[1] < tt) { tt = -o[1] / d[1]; ne = 'su' }
      const oc = o.map((x, i) => x - KURE[i]), b = nok(oc, d), del = b * b - nok(oc, oc) + R * R
      if (del > 0) for (const k of [-b - Math.sqrt(del), -b + Math.sqrt(del)]) if (k > 1e-4 && k < tt) { tt = k; ne = 'cam' }
      if (!ne) { yerler.push(o.map((x, i) => x + d[i] * 30)); adlar.push('gökyüzü'); break }
      const p = o.map((x, i) => x + d[i] * tt)
      yerler.push(p)
      if (ne === 'tas') {
        let n = this.agac.normal(m.no)
        if (nok(n, d) > 0) n = n.map((x) => -x)
        adlar.push(['sütun', 'oyma taş', 'açık kemer taşı', 'kızıl kemer taşı'][this.agac.parca[m.no]])
        d = yarikure(n); turler.push(1)
      } else if (ne === 'su') {
        adlar.push('su')
        if (Math.random() < 0.94) { d = yans(d, [0, 1, 0]); turler.push(2) } else { d = yarikure([0, 1, 0]); turler.push(1) }
      } else {
        let n = p.map((x, i) => (x - KURE[i]) / R)
        const disari = nok(n, d) < 0
        if (!disari) n = n.map((x) => -x)
        const oran = disari ? 1 / 1.5 : 1.5, c = -nok(n, d), k = 1 - oran * oran * (1 - c * c)
        const kir = k > 0 ? d.map((x, i) => oran * x + (oran * c - Math.sqrt(k)) * n[i]) : null
        const cc = disari ? c : Math.sqrt(Math.max(k, 0)), F = kir ? 0.04 + 0.96 * (1 - cc) ** 5 : 1
        d = Math.random() < F ? yans(d, n) : bir(kir)
        adlar.push(disari ? 'cama giriş' : kir ? 'camdan çıkış' : 'cam')
        turler.push(3)
      }
      o = p
    }
    const c = this.kendi, bas = (this.kendiSira++ % 24) * 12
    let u = 0
    for (let k = 0; k < 12; k++) {
      if (k + 1 < yerler.length) {
        const a = yerler[k], b = yerler[k + 1], n = uz([b[0] - a[0], b[1] - a[1], b[2] - a[2]])
        c.koy(bas + k, a, b, TUR_RENK[turler[k]], [u, u + n, 1, t])
        u += n
      } else if (bas + k < c.g.instanceCount) c.koy(bas + k, [0, -9, 0], [0, -9, 0], [0, 0, 0], [1e9, 1e9, 0, t])
    }
    c.tazele()
    return { adlar, yerler, sure: u / 16 }
  }
}
