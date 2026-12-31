// Ekranda sabit kalınlıkta duran çizgiler: ışın yolları ve kutu kenarları.
import { BufferAttribute, DoubleSide, InstancedBufferAttribute, InstancedBufferGeometry, Mesh, NormalBlending, ShaderMaterial, GLSL3, Vector2 } from 'three'

const KOSE = /* glsl */`
in vec3 aA, aB, aRenk;
in vec4 aBilgi;
uniform vec2 uEkran;
uniform float uKalin;
out float vKenar, vT;
flat out vec4 vBilgi;
flat out vec3 vRenk;
void main() {
  vec4 a = viewMatrix * vec4(aA, 1.), b = viewMatrix * vec4(aB, 1.);
  float ta = aBilgi.x, tb = aBilgi.y, yakin = -.03;
  vBilgi = aBilgi; vRenk = aRenk; vKenar = 0.; vT = 0.;
  if (a.z > yakin && b.z > yakin) { gl_Position = vec4(2., 2., 2., 1.); return; }
  if (a.z > yakin) { float k = (yakin - b.z) / (a.z - b.z); a = mix(b, a, k); ta = mix(tb, ta, k); }
  if (b.z > yakin) { float k = (yakin - a.z) / (b.z - a.z); b = mix(a, b, k); tb = mix(ta, tb, k); }
  vec4 ca = projectionMatrix * a, cb = projectionMatrix * b;
  vec2 pa = ca.xy / ca.w * uEkran, pb = cb.xy / cb.w * uEkran;
  vec2 y = pb - pa; float u = length(y); y = u > 1e-4 ? y / u : vec2(1., 0.);
  float yari = uKalin * .5 + 1.;
  vec4 p = mix(ca, cb, position.x);
  vec2 kay = vec2(-y.y, y.x) * position.y * yari + y * (position.x * 2. - 1.) * uKalin * .5;
  p.xy += kay * 2. / uEkran * p.w;
  gl_Position = p;
  vKenar = position.y * yari;
  vT = mix(ta, tb, position.x);
}`

/** mod: ışığın alfa kuralı; `alfa` ve `renk` değişkenlerini doldurur. */
export class Cizgiler {
  constructor(kapasite, kural, uniforms = {}, ayar = {}) {
    const g = this.g = new InstancedBufferGeometry()
    g.setAttribute('position', new BufferAttribute(new Float32Array([0, -1, 0, 1, -1, 0, 0, 1, 0, 1, 1, 0]), 3))
    g.setIndex([0, 1, 2, 2, 1, 3])
    for (const [ad, n] of [['aA', 3], ['aB', 3], ['aRenk', 3], ['aBilgi', 4]]) g.setAttribute(ad, new InstancedBufferAttribute(new Float32Array(kapasite * n), n))
    g.instanceCount = 0
    this.kapasite = kapasite
    this.u = { uEkran: { value: new Vector2(1, 1) }, uKalin: { value: 1.6 }, uAlfa: { value: 1 }, ...uniforms }
    this.mesh = new Mesh(g, new ShaderMaterial({
      glslVersion: GLSL3, uniforms: this.u, vertexShader: KOSE, transparent: true, depthWrite: false, side: DoubleSide, blending: NormalBlending,
      fragmentShader: /* glsl */`precision highp float;
        uniform float uKalin, uAlfa; ${Object.keys(uniforms).map((k) => `uniform float ${k};`).join('')}
        in float vKenar, vT; flat in vec4 vBilgi; flat in vec3 vRenk; out vec4 o;
        void main() {
          float alfa = 1.; vec3 renk = vRenk;
          ${kural}
          alfa *= uAlfa * clamp(uKalin * .5 + .5 - abs(vKenar), 0., 1.);
          if (alfa < .004) discard;
          o = vec4(renk, alfa);
        }`, ...ayar,
    }))
    this.mesh.frustumCulled = false
  }

  koy(i, a, b, renk, bilgi) {
    const at = this.g.attributes
    at.aA.array.set(a, 3 * i); at.aB.array.set(b, 3 * i); at.aRenk.array.set(renk, 3 * i); at.aBilgi.array.set(bilgi, 4 * i)
    if (i >= this.g.instanceCount) this.g.instanceCount = i + 1
  }

  tazele() { for (const ad of ['aA', 'aB', 'aRenk', 'aBilgi']) this.g.attributes[ad].needsUpdate = true }
}
