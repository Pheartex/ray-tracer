// Ziyaretçinin attığı ışın için küçük bir kutu ağacı. Program SAH kullanıyor; burada tek ışın
// için ortadan bölmek yetiyor ve ağaç kurulurken sayfa takılmıyor.

export class Agac {
  constructor({ konum, az, boy, sira, ucgen }) {
    const n = ucgen
    const P = this.P = new Float32Array(9 * n)
    for (let i = 0; i < 3 * n; i++) for (let k = 0; k < 3; k++) P[3 * i + k] = az[k] + boy[k] * konum[4 * sira[i] + k] / 65535
    const M = new Float32Array(3 * n)
    for (let i = 0; i < n; i++) for (let k = 0; k < 3; k++) M[3 * i + k] = (P[9 * i + k] + P[9 * i + 3 + k] + P[9 * i + 6 + k]) / 3
    this.sira = new Uint32Array(n).map((_, i) => i)
    this.parca = new Uint8Array(n).map((_, i) => konum[4 * sira[3 * i] + 3])
    const K = this.K = new Float32Array(6 * 2 * n), B = this.B = new Uint32Array(2 * 2 * n)
    const T = this.sira
    let son = 1
    const yigin = [[0, 0, n]]
    while (yigin.length) {
      const [d, bas, bit] = yigin.pop()
      const kutu = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9], orta = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9]
      for (let i = bas; i < bit; i++) {
        const t = T[i]
        for (let k = 0; k < 3; k++) {
          for (let c = 0; c < 9; c += 3) { const v = P[9 * t + c + k]; if (v < kutu[k]) kutu[k] = v; if (v > kutu[k + 3]) kutu[k + 3] = v }
          const m = M[3 * t + k]
          if (m < orta[k]) orta[k] = m
          if (m > orta[k + 3]) orta[k + 3] = m
        }
      }
      K.set(kutu, 6 * d)
      if (bit - bas <= 6) { B[2 * d] = bas; B[2 * d + 1] = bit - bas; continue }
      let e = 0
      for (let k = 1; k < 3; k++) if (orta[k + 3] - orta[k] > orta[e + 3] - orta[e]) e = k
      const kes = (orta[e] + orta[e + 3]) / 2
      let i = bas, j = bit - 1
      while (i <= j) { if (M[3 * T[i] + e] < kes) i++; else { const g = T[i]; T[i] = T[j]; T[j--] = g } }
      if (i === bas || i === bit) i = (bas + bit) >> 1
      B[2 * d] = son; B[2 * d + 1] = 0
      yigin.push([son, bas, i], [son + 1, i, bit])
      son += 2
    }
  }

  /** En yakın üçgen: { t, no } ya da null. */
  kesis(o, d, enCok = Infinity) {
    const { K, B, T = this.sira, P } = this
    const x = 1 / d[0], y = 1 / d[1], z = 1 / d[2]
    const girer = (n) => {
      const a = (K[6 * n] - o[0]) * x, b = (K[6 * n + 3] - o[0]) * x, c = (K[6 * n + 1] - o[1]) * y, e = (K[6 * n + 4] - o[1]) * y, f = (K[6 * n + 2] - o[2]) * z, g = (K[6 * n + 5] - o[2]) * z
      const g0 = Math.max(Math.min(a, b), Math.min(c, e), Math.min(f, g), 0), c0 = Math.min(Math.max(a, b), Math.max(c, e), Math.max(f, g), enCok)
      return g0 <= c0 ? g0 : Infinity
    }
    let no = -1
    const yigin = [0]
    while (yigin.length) {
      const n = yigin.pop()
      if (girer(n) >= enCok) continue
      if (!B[2 * n + 1]) {
        const s = B[2 * n], a = girer(s), b = girer(s + 1)
        if (a < b) { if (b < enCok) yigin.push(s + 1); yigin.push(s) } else { if (a < enCok) yigin.push(s); if (b < enCok) yigin.push(s + 1) }
        continue
      }
      for (let i = B[2 * n]; i < B[2 * n] + B[2 * n + 1]; i++) {
        const q = 9 * T[i]
        const e1x = P[q + 3] - P[q], e1y = P[q + 4] - P[q + 1], e1z = P[q + 5] - P[q + 2]
        const e2x = P[q + 6] - P[q], e2y = P[q + 7] - P[q + 1], e2z = P[q + 8] - P[q + 2]
        const px = d[1] * e2z - d[2] * e2y, py = d[2] * e2x - d[0] * e2z, pz = d[0] * e2y - d[1] * e2x
        const det = e1x * px + e1y * py + e1z * pz
        if (Math.abs(det) < 1e-12) continue
        const sx = o[0] - P[q], sy = o[1] - P[q + 1], sz = o[2] - P[q + 2]
        const u = (sx * px + sy * py + sz * pz) / det
        if (u < 0 || u > 1) continue
        const qx = sy * e1z - sz * e1y, qy = sz * e1x - sx * e1z, qz = sx * e1y - sy * e1x
        const v = (d[0] * qx + d[1] * qy + d[2] * qz) / det
        if (v < 0 || u + v > 1) continue
        const t = (e2x * qx + e2y * qy + e2z * qz) / det
        if (t > 1e-4 && t < enCok) { enCok = t; no = T[i] }
      }
    }
    return no < 0 ? null : { t: enCok, no }
  }

  normal(no) {
    const P = this.P, q = 9 * no
    const a = [P[q + 3] - P[q], P[q + 4] - P[q + 1], P[q + 5] - P[q + 2]], b = [P[q + 6] - P[q], P[q + 7] - P[q + 1], P[q + 8] - P[q + 2]]
    const n = [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
    const u = Math.hypot(...n)
    return n.map((v) => v / u)
  }
}
