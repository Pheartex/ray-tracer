// araclar/site_verisi.c'nin yazdığı dosyaları okur. Sıra ve biçim orada anlatılıyor.

async function indir(ad, ilerle = () => {}) {
  const yanit = await fetch(`veri/${ad}.dat`)
  if (!yanit.ok) throw new Error(`${ad}: ${yanit.status}`)
  const toplam = Number(yanit.headers.get('content-length')) || 0
  let gelen = 0
  const sayac = new TransformStream({
    transform(parca, k) { gelen += parca.byteLength; if (toplam) ilerle(gelen / toplam); k.enqueue(parca) },
  })
  return new Response(yanit.body.pipeThrough(sayac).pipeThrough(new DecompressionStream('gzip'))).arrayBuffer()
}

class Okuyucu {
  constructor(tampon) { this.t = tampon; this.g = new DataView(tampon); this.i = 0 }
  u32() { const x = this.g.getUint32(this.i, true); this.i += 4; return x }
  f32() { const x = this.g.getFloat32(this.i, true); this.i += 4; return x }
  vec() { return [this.f32(), this.f32(), this.f32()] }
  dizi(Tur, n) {
    const son = this.i + n * Tur.BYTES_PER_ELEMENT
    const d = new Tur(this.t.slice(this.i, son))
    this.i = son
    return d
  }
}

/** Eksen eksen ve farkla yazılmış 16 bitlik konumlar; dördüncü bileşen `w`den gelir. */
function konumOku(o, n) {
  const az = o.vec(), boy = o.vec()
  const konum = new Uint16Array(4 * n)
  for (let k = 0; k < 3; k++) {
    const fark = o.dizi(Uint16Array, n)
    let x = 0
    for (let i = 0; i < n; i++) { x = (x + fark[i]) & 65535; konum[4 * i + k] = x }
  }
  return { az, boy, konum }
}

/** Renk düzlemlerini (önce bütün kırmızılar, sonra yeşiller…) köşe köşe dizer. */
function dizle(kaynak, n, Tur) {
  const d = new Tur(4 * n)
  for (let k = 0; k < 3; k++) for (let i = 0; i < n; i++) d[4 * i + k] = kaynak[k * n + i]
  return d
}

export async function orguAl(ad, ilerle) {
  const o = new Okuyucu(await indir(ad, ilerle))
  const n = o.u32(), ucgen = o.u32(), parca = o.u32()
  const renkler = Array.from({ length: parca }, () => o.vec())
  const yer = konumOku(o, n)
  const normal = dizle(o.dizi(Int8Array, 3 * n), n, Int8Array)
  const parcalar = o.dizi(Uint8Array, n)
  for (let i = 0; i < n; i++) yer.konum[4 * i + 3] = parcalar[i]
  const tek = dizle(o.dizi(Uint8Array, 3 * n), n, Uint8Array)
  const hepsi = dizle(o.dizi(Uint8Array, 3 * n), n, Uint8Array)
  const m = 3 * ucgen
  const b = [0, 1, 2, 3].map(() => o.dizi(Uint8Array, m))
  const sira = new Uint32Array(m)
  let x = 0
  for (let i = 0; i < m; i++) { x = (x + (b[0][i] | b[1][i] << 8 | b[2][i] << 16 | b[3][i] << 24)) | 0; sira[i] = x }
  return { n, ucgen, renkler, ...yer, normal, tek, hepsi, sira }
}

/** İlk çarpma noktaları ve ışın yolları. */
export async function isinAl(ad, ilerle) {
  const o = new Okuyucu(await indir(ad, ilerle))
  const n = o.u32()
  const yer = konumOku(o, n)
  const bir = dizle(o.dizi(Uint8Array, 3 * n), n, Uint8Array)
  const cok = dizle(o.dizi(Uint8Array, 3 * n), n, Uint8Array)
  const tur = o.dizi(Uint8Array, n)
  for (let i = 0; i < n; i++) yer.konum[4 * i + 3] = tur[i]
  const yollar = Array.from({ length: o.u32() }, () => Array.from({ length: o.u32() }, () => ({ tur: o.u32(), yer: o.vec() })))
  return { n, ...yer, bir, cok, yollar }
}

/** Kutu ağacının ilk katları ve tek ışının ağaçtaki yolu. */
export async function agacAl(ad, ilerle) {
  const o = new Okuyucu(await indir(ad, ilerle))
  const kutu = () => ({ kat: o.f32(), az: o.vec(), cok: o.vec() })
  const ucgen = o.u32(), dugum = o.u32()
  const kutular = Array.from({ length: o.u32() }, kutu)
  const goz = o.vec(), hedef = o.vec(), kutuTesti = o.u32(), ucgenTesti = o.u32()
  const adimlar = Array.from({ length: o.u32() }, kutu)
  return { ucgen, dugum, kutular, goz, hedef, kutuTesti, ucgenTesti, adimlar }
}
