// Kamera yolu: anahtarlar arasından düzgün geçen eğri (düzgün olmayan aralıklı Catmull-Rom).

export const kis = (x, a = 0, b = 1) => Math.min(b, Math.max(a, x))
export const karis = (a, b, t) => a + (b - a) * t
/** a'da 0, b'de 1 olan yumuşak geçiş. */
export const gecis = (a, b, x) => { const t = kis((x - a) / (b - a)); return t * t * (3 - 2 * t) }
/** Kare hızından bağımsız yumuşatma. */
export const yaklas = (x, hedef, hiz, dt) => karis(hedef, x, Math.exp(-hiz * dt))

function deger(k, s, oku) {
  const n = k.length
  if (s <= k[0].s) return oku(k[0])
  if (s >= k[n - 1].s) return oku(k[n - 1])
  let i = 1
  while (k[i].s < s) i++
  const a = k[Math.max(0, i - 2)], b = k[i - 1], c = k[i], d = k[Math.min(n - 1, i + 1)]
  const h = c.s - b.s, t = (s - b.s) / h, t2 = t * t, t3 = t2 * t
  // dur: kamera orada gerçekten dursun; eğri yoksa anahtarın üstünden kayarak geçerdi.
  const m1 = a === b || b.dur ? 0 : (oku(c) - oku(a)) / (c.s - a.s)
  const m2 = d === c || c.dur ? 0 : (oku(d) - oku(b)) / (d.s - b.s)
  return (2 * t3 - 3 * t2 + 1) * oku(b) + (t3 - 2 * t2 + t) * h * m1 + (3 * t2 - 2 * t3) * oku(c) + (t3 - t2) * h * m2
}

/** Anahtar: { s, y: [konum], b: [bakılan nokta], f: dikey görüş açısı, dur }. */
export function kameraYolu(anahtarlar, s, kamera, dar) {
  for (let i = 0; i < 3; i++) {
    kamera.position.setComponent(i, deger(anahtarlar, s, (k) => (dar && k.dy ? k.dy : k.y)[i]))
    kamera.userData.bak.setComponent(i, deger(anahtarlar, s, (k) => (dar && k.db ? k.db : k.b)[i]))
  }
  const f = deger(anahtarlar, s, (k) => k.f)
  // Dik ekranda yanlardan taşan sahne sığsın diye görüş açısı büyüyor.
  const genis = Math.max(1, Math.min(1.75, 1.25 / kamera.aspect))
  kamera.fov = 2 * Math.atan(Math.tan(f * Math.PI / 360) * genis) * 180 / Math.PI
  kamera.lookAt(kamera.userData.bak)
}
