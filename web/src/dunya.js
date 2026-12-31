// Programın bir sahnesini gezilebilir hâle getiren ortak parçalar: geometri, gökyüzü, su, gölge.
// Işık programdan geliyor: dolaylı kısmı köşelerde hazır, güneş ise programdaki gibi keskin gölgeli.
import {
  BufferAttribute, BufferGeometry, Color, DepthTexture, DoubleSide, GLSL3, HalfFloatType, LessEqualCompare, LinearFilter,
  Matrix4, Mesh, NearestFilter, OrthographicCamera, PlaneGeometry, RedFormat, RGBAFormat, Scene, ShaderMaterial, UnsignedByteType, UnsignedIntType,
  Vector2, Vector3, WebGLRenderTarget,
} from 'three'
import { DALGA, GOLGE, ORTAK } from './glsl.js'

const v3 = (a) => new Vector3(...a)

export class Dunya {
  /** hava: programdaki Hava, güneş ve poz değerleri. */
  constructor({ ufuk, tepe, gunes, gunesYon, guc, poz, dalga, su, suYansima, sinir, golgeBoy = 4096 }) {
    this.sahne = new Scene()
    this.sahne.matrixWorldAutoUpdate = true
    this.poz = 2 ** poz
    this.sinir = sinir
    this.golgeBoy = golgeBoy
    this.u = {
      uUfuk: { value: v3(ufuk) }, uTepe: { value: v3(tepe) }, uGunes: { value: v3(gunes).multiplyScalar(guc) }, uGunesYon: { value: v3(gunesYon).normalize() },
      uGoz: { value: new Vector3() }, uPoz: { value: this.poz }, uHam: { value: 0 }, uAyna: { value: 1 }, uZaman: { value: 0 }, uSekme: { value: 2 }, uKis: { value: 1 }, uBelir: { value: 1 },
      uBosluk: { value: new Color(0, 0, 0) },
      uGolge: { value: null }, uGolgeM: { value: new Matrix4() }, uGolgeAyar: { value: new Vector3() },
      uDalga: { value: dalga }, uSuRenk: { value: v3(su) }, uSuYansima: { value: suYansima },
      uYansima: { value: null }, uYansimaBoy: { value: new Vector2(1, 1) }, uEkran: { value: new Vector2(1, 1) }, uVP: { value: new Matrix4() }, uPikselAci: { value: .001 },
      uKup: { value: null }, uKupM: { value: new Vector3() }, uKupta: { value: 0 },
    }
    this.golgeSahnesi = new Scene()
    this._gok()
    this._su()
  }

  _gok() {
    const m = new ShaderMaterial({
      glslVersion: GLSL3, uniforms: this.u, depthWrite: false, side: DoubleSide,
      vertexShader: `out vec3 vYon; uniform float uAyna; void main() {
        vec4 p = vec4(position.xy, 1., 1.);
        vec3 g = vec3(p.x / projectionMatrix[0][0], p.y / projectionMatrix[1][1], -1.);
        vYon = transpose(mat3(viewMatrix)) * g; vYon.y *= uAyna; gl_Position = p; }`,
      fragmentShader: `${ORTAK} in vec3 vYon; out vec4 o; void main() { if (gelmedi()) discard; o = cikti(gok(normalize(vYon)), 400.); }`,
    })
    this.gok = new Mesh(new PlaneGeometry(2, 2), m)
    this.gok.frustumCulled = false
    this.gok.renderOrder = 10
    this.sahne.add(this.gok)
  }

  _su() {
    const m = new ShaderMaterial({
      glslVersion: GLSL3, uniforms: this.u, side: DoubleSide,
      vertexShader: 'out vec3 vP; uniform vec3 uGoz; void main() { vP = vec3(position.x * 3000. + uGoz.x, 0., position.y * 3000. + uGoz.z); gl_Position = projectionMatrix * viewMatrix * vec4(vP, 1.); }',
      fragmentShader: `${ORTAK} ${DALGA} ${GOLGE}
        uniform sampler2D uYansima; uniform samplerCube uKup; uniform vec3 uKupM, uSuRenk; uniform vec2 uEkran; uniform mat4 uVP; uniform float uSuYansima, uPikselAci, uKupta;
        in vec3 vP; out vec4 o;
        vec2 ekrana(vec3 q) { vec4 c = uVP * vec4(q, 1.); return c.xy / c.w * .5 + .5; }
        /* Suyun altındaki ayna dünya baştan çizildi. Dalga ışını hafifçe saptırıyor: çarptığı yer
           bulunup ayna dünyada o noktaya bakılıyor. */
        vec3 yansiyan(vec3 V, vec3 N, float su) {
          vec3 R = reflect(V, N);
          vec2 uv = gl_FragCoord.xy / uEkran;
          float t = clamp(textureLod(uYansima, uv, 0.).a - su, .02, 400.);
          for (int i = 0; i < 2; i++) {
            vec3 q = vP + R * t; q.y = -q.y;
            uv = ekrana(q);
            t = clamp(textureLod(uYansima, clamp(uv, .001, .999), 0.).a - su, .02, 400.);
          }
          vec3 q = vP + R * t; q.y = -q.y;
          return textureLod(uYansima, clamp(ekrana(q), .001, .999), 0.).rgb;
        }
        void main() {
          if (gelmedi()) discard;
          vec3 V = vP - uGoz; float su = length(V); V /= su;
          float kayip;
          vec3 N = dalgaNormali(vP, V, su * uPikselAci / max(-V.y, .02), kayip);
          vec3 y;
          if (uKupta > .5) {
            vec3 q = vP + reflect(V, N) * 6.; q.y = -q.y;
            y = texture(uKup, q - uKupM).rgb;
          } else {
            /* Seçilemeyecek kadar uzak dalgalar yansımayı dikine dağıtır. */
            vec2 yon = normalize(V.xz) * kayip * 1.2;
            y = .4 * yansiyan(V, N, su);
            y += .3 * yansiyan(V, normalize(N + vec3(yon.x, 0., yon.y)), su);
            y += .3 * yansiyan(V, normalize(N - vec3(yon.x, 0., yon.y) * .8), su);
          }
          float g = golge(vP, vec3(0., 1., 0.));
          vec3 boya = uSuRenk * (uGunes * max(uGunesYon.y, 0.) * g + min(uSekme, 1.) * mix(uUfuk, uTepe, .6) * .7);
          vec3 c = y * uSuYansima * min(uSekme, 1.) + boya * (1. - uSuYansima);
          o = cikti(c, su);
        }`,
    })
    this.su = new Mesh(new PlaneGeometry(2, 2), m)
    this.su.frustumCulled = false
    this.su.renderOrder = 5
    this.sahne.add(this.su)
  }

  /** Programın geometrisi. doku: yakından bakılınca taşın düz boya gibi durmaması için eklenen
      ince pürüz (GLSL, `renk` ve `N` değişkenlerini değiştirir). */
  orguEkle(orgu, doku = '') {
    const g = new BufferGeometry()
    g.setAttribute('aKose', new BufferAttribute(orgu.konum, 4, false))
    g.setAttribute('aNormal', new BufferAttribute(orgu.normal, 4, true))
    g.setAttribute('aTek', new BufferAttribute(orgu.tek, 4, true))
    g.setAttribute('aHepsi', new BufferAttribute(orgu.hepsi, 4, true))
    g.setIndex(new BufferAttribute(orgu.sira, 1))
    const yer = { uAz: { value: v3(orgu.az) }, uBoy: { value: v3(orgu.boy) } }
    const renkler = orgu.renkler.map((r) => `vec3(${r.map((x) => x.toFixed(4)).join(',')})`)
    const m = new ShaderMaterial({
      glslVersion: GLSL3, uniforms: { ...this.u, ...yer }, side: DoubleSide,
      vertexShader: `
        in vec4 aKose, aNormal, aTek, aHepsi; /* aKose.w: parça numarası */
        uniform vec3 uAz, uBoy; uniform float uAyna, uSekme;
        out vec3 vP, vN, vI, vRenk; flat out int vParca;
        const vec3 RENK[${renkler.length}] = vec3[${renkler.length}](${renkler.join(',')});
        void main() {
          vP = uAz + uBoy * aKose.xyz / 65535.;
          vN = aNormal.xyz;
          vec3 a = 2. * aTek.rgb * aTek.rgb, b = 2. * aHepsi.rgb * aHepsi.rgb;
          vI = uSekme < 1. ? a * uSekme : mix(a, b, uSekme - 1.);
          vParca = int(aKose.w + .5); vRenk = RENK[vParca];
          gl_Position = projectionMatrix * viewMatrix * vec4(vP.x, vP.y * uAyna, vP.z, 1.);
        }`,
      fragmentShader: `${ORTAK} ${GOLGE}
        in vec3 vP, vN, vI, vRenk; flat in int vParca; out vec4 o;
        void main() {
          if (uAyna < 0. && vP.y < 0.) discard;
          if (gelmedi()) discard;
          vec3 N = normalize(vN), renk = vRenk;
          float su = length(vP - uGoz);
          ${doku}
          vec3 isik = uGunes * max(dot(N, uGunesYon), 0.);
          if (isik.x > 0.) isik *= golge(vP, normalize(vN));
          o = cikti(renk * (isik + vI), su);
        }`,
    })
    const mesh = new Mesh(g, m)
    mesh.frustumCulled = false
    this.sahne.add(mesh)

    const golge = new Mesh(g, new ShaderMaterial({
      glslVersion: GLSL3, uniforms: yer, side: DoubleSide, colorWrite: false,
      vertexShader: 'in vec4 aKose; uniform vec3 uAz, uBoy; void main() { gl_Position = projectionMatrix * viewMatrix * vec4(uAz + uBoy * aKose.xyz / 65535., 1.); }',
      fragmentShader: 'void main() {}',
    }))
    golge.frustumCulled = false
    this.golgeSahnesi.add(golge)
    return mesh
  }

  /** Güneş de sahne de durduğu için gölge haritası bir kez çiziliyor. */
  golgeCiz(renderer) {
    const [az, cok] = this.sinir, yon = this.u.uGunesYon.value
    const k = new OrthographicCamera(-1, 1, 1, -1, 0, 1)
    k.position.copy(yon).multiplyScalar(10)
    k.lookAt(0, 0, 0)
    k.updateMatrixWorld()
    const p = new Vector3(), a = new Vector3(1e9, 1e9, 1e9), b = a.clone().negate()
    for (let i = 0; i < 8; i++) {
      p.set(i & 1 ? az[0] : cok[0], i & 2 ? az[1] : cok[1], i & 4 ? az[2] : cok[2]).applyMatrix4(k.matrixWorldInverse)
      a.min(p); b.max(p)
    }
    Object.assign(k, { left: a.x, right: b.x, bottom: a.y, top: b.y, near: -b.z - 2, far: -a.z + 1 })
    k.updateProjectionMatrix()
    const boy = Math.min(this.golgeBoy, renderer.capabilities.maxTextureSize)
    const derin = new DepthTexture(boy, boy, UnsignedIntType)
    derin.compareFunction = LessEqualCompare
    derin.minFilter = derin.magFilter = LinearFilter
    const rt = new WebGLRenderTarget(boy, boy, { format: RedFormat, type: UnsignedByteType, minFilter: NearestFilter, magFilter: NearestFilter, depthTexture: derin })
    renderer.setRenderTarget(rt)
    renderer.clear()
    renderer.render(this.golgeSahnesi, k)
    renderer.setRenderTarget(null)
    const teksel = Math.max(b.x - a.x, b.y - a.y) / boy
    this.u.uGolge.value = derin
    this.u.uGolgeM.value.multiplyMatrices(k.projectionMatrix, k.matrixWorldInverse)
    this.u.uGolgeAyar.value.set(1 / boy, teksel * 1.6, teksel * 1.2 / (k.far - k.near))
    this.golgeRT = rt
  }

  boyutla(en, boy, olcek) {
    this.yansimaRT?.dispose()
    this.yansimaRT = new WebGLRenderTarget(Math.max(2, Math.round(en * olcek)), Math.max(2, Math.round(boy * olcek)), { type: HalfFloatType, format: RGBAFormat, minFilter: LinearFilter, magFilter: LinearFilter, samples: olcek > .6 ? 4 : 0 })
    this.u.uYansima.value = this.yansimaRT.texture
  }

  /** Ayna dünyayı sudaki yansıma için, sonra sahnenin kendisini hedefe çizer. */
  ciz(renderer, kamera, hedef, once) {
    const u = this.u
    kamera.updateMatrixWorld()
    renderer.getDrawingBufferSize(u.uEkran.value)
    if (hedef) u.uEkran.value.set(hedef.width, hedef.height)
    u.uVP.value.multiplyMatrices(kamera.projectionMatrix, kamera.matrixWorldInverse)
    u.uPikselAci.value = 2 * Math.tan(kamera.fov * Math.PI / 360) / u.uEkran.value.y
    this.gorunur(true)
    if (u.uSekme.value > 0) {
      u.uHam.value = 1; u.uAyna.value = -1
      u.uGoz.value.copy(kamera.position).setY(-kamera.position.y)
      this.su.visible = false
      renderer.setRenderTarget(this.yansimaRT)
      renderer.clear()
      renderer.render(this.sahne, kamera)
    }
    u.uHam.value = 0; u.uAyna.value = 1
    u.uGoz.value.copy(kamera.position)
    this.su.visible = true
    this.gorunur(false)
    renderer.setRenderTarget(hedef ?? null)
    renderer.setClearColor(u.uBosluk.value, 1)
    renderer.clear()
    once?.()
    renderer.render(this.sahne, kamera)
  }

  /** Yansımada görünmeyecek şeyleri (ışın çizgileri gibi) saklamak için. */
  gorunur() {}
}
