import '@fontsource-variable/familjen-grotesk'
import Lenis from 'lenis'
import { LinearFilter, LinearMipmapLinearFilter, Matrix3, Matrix4, PerspectiveCamera, Quaternion, RepeatWrapping, TextureLoader, Vector2, Vector3, WebGLRenderer } from 'three'
import * as D from './domino.js'
import * as K from './kapadokya.js'
import * as S from './sarnic.js'
import { gecis, kis, yaklas } from './ray.js'
import { agacAl, isinAl, orguAl } from './veri.js'

const kok = document.documentElement
const bul = (s) => document.querySelector(s)
const sayi = new Intl.NumberFormat('tr-TR')
const SAKIN = matchMedia('(prefers-reduced-motion: reduce)').matches
const EN_BOY = 16 / 9

// --- Gezintiden sonraki bölüm: 3B olmadan da çalışır ---
{
  const kiyas = bul('#kiyas'), ayrim = bul('#ayrim')
  const kaydir = () => kiyas.style.setProperty('--x', `${ayrim.value}%`)
  ayrim.addEventListener('input', kaydir)
  kaydir()
  for (const d of document.querySelectorAll('.sec button')) {
    d.addEventListener('click', () => {
      for (const x of document.querySelectorAll('.sec button')) x.setAttribute('aria-pressed', x === d)
      const [temiz, kumlu] = kiyas.querySelectorAll('img')
      temiz.src = `img/${d.dataset.ad}-256.webp`
      kumlu.src = `img/${d.dataset.ad}-1.webp`
    })
  }
}

function yalin(neden) {
  console.warn('3B gezinti kapalı:', neden)
  kok.classList.add('yalin')
  for (const i of document.querySelectorAll('[data-src]')) i.src = i.dataset.src
}

if (kok.classList.contains('dosya')) yalin('dosyadan açıldı')
else {
  try { baslat() } catch (h) { yalin(h) }
}

function baslat() {
  const tuval = bul('#tuval')
  const r = new WebGLRenderer({ canvas: tuval, antialias: true, alpha: false, powerPreference: 'high-performance', stencil: false })
  r.autoClear = false
  r.extensions.get('EXT_color_buffer_float')
  const zaman = r.extensions.get('EXT_disjoint_timer_query_webgl2')
  const gl = r.getContext()

  const dokunmatik = matchMedia('(pointer: coarse)').matches
  const az = dokunmatik || Math.min(screen.width, screen.height) < 700
  const kalite = az
    ? { golge: 2048, kup: 256, dpr: 1.5, yansima: 0.5, iz: 0.6, pay: 4, sekme: 4 }
    : { golge: 4096, kup: 512, dpr: 1.75, yansima: 0.75, iz: 1, pay: 2, sekme: 6 }

  const kamera = new PerspectiveCamera(48, 1, 0.02, 6000)
  kamera.userData.bak = new Vector3()

  // --- Küre kapıları: sıradaki sahnenin programdaki görüntüsü, programın kendi kamerasıyla ---
  const yon = (goz, bak) => new Quaternion().setFromRotationMatrix(new Matrix4().lookAt(new Vector3(...goz), new Vector3(...bak), new Vector3(0, 1, 0)))
  const doku = new TextureLoader()
  const al = (yol, mip) => {
    const t = doku.load(yol, () => { kirli = true })
    t.minFilter = mip ? LinearMipmapLinearFilter : LinearFilter
    t.generateMipmaps = !!mip
    t.wrapS = RepeatWrapping
    return t
  }
  const kapi = (ad, { GOZ, BAK, FOV }, oncekiYon) => {
    const q = yon(GOZ, BAK), t = Math.tan(FOV * Math.PI / 360)
    const m = new Matrix3().setFromMatrix4(new Matrix4().makeRotationFromQuaternion(q.clone().invert()))
    // Kamera -z'ye bakar; gölgelendirici ilerisini artı istiyor.
    m.elements[2] *= -1; m.elements[5] *= -1; m.elements[8] *= -1
    const donus = oncekiYon ? new Matrix3().setFromMatrix4(new Matrix4().makeRotationFromQuaternion(q.clone().multiply(oncekiYon.clone().invert()))) : new Matrix3()
    return { pano: al(`veri/pano-${ad}.webp`), resim: al(`img/${ad}.webp`), resimM: m, resimAci: new Vector2(t * EN_BOY, t), donus }
  }
  let kirli = true
  const kSon = (sinif, s) => { sinif.kamera(s, kamera, false); return kamera.quaternion.clone() }

  const sarnic = new S.Sarnic(kalite)
  const domino = new D.Domino(r, kalite)
  const kapadokya = new K.Kapadokya(kalite)
  const kapiD = kapi('domino', D, kSon(sarnic, 5))
  const kapiK = kapi('kapadokya', K, kSon(domino, 8))
  domino.resimler(kapiD, kapiK)
  kapadokya.perdeKoy(kapiK)

  // --- Kaydırma: her bölüm s ekseninde bir aralık ---
  const duraklar = [...document.querySelectorAll('.durak')].map((el) => ({ el, a: Number(el.dataset.s), yazi: el.querySelector('.yazi') }))
  duraklar.forEach((d, i) => { d.b = duraklar[i + 1]?.a ?? Number(d.el.dataset.son) })
  const lenis = SAKIN ? null : new Lenis({ lerp: 0.085, wheelMultiplier: 0.9, anchors: true })
  let boyEkran = innerHeight
  const olc = () => {
    boyEkran = innerHeight
    for (const d of duraklar) { d.ust = d.el.getBoundingClientRect().top + scrollY; d.boy = d.el.offsetHeight - bul('.yazi').offsetHeight }
    zeminUst = bul('.zemin').getBoundingClientRect().top + scrollY
  }
  let zeminUst = 1e9
  const konum = (y) => {
    for (const d of duraklar) if (y < d.ust + d.boy || d === duraklar.at(-1)) return d.a + (d.b - d.a) * kis((y - d.ust) / d.boy)
  }

  // --- Boyut ---
  let dpr = 0
  const tavan = () => Math.min(devicePixelRatio, kalite.dpr)
  const ekran = new Vector2()
  function boyutla() {
    const en = innerWidth, boy = tuval.clientHeight || innerHeight
    r.setPixelRatio(dpr ||= tavan())
    r.setSize(en, boy, false)
    r.getDrawingBufferSize(ekran)
    kamera.aspect = en / boy
    sarnic.boyutla(ekran.x, ekran.y, kalite.yansima)
    kapadokya.boyutla(ekran.x, ekran.y, kalite.yansima)
    domino.boyutla(ekran.x, ekran.y)
    olc()
    kirli = true
  }
  let bekle
  addEventListener('resize', () => {
    // Telefonda adres çubuğu açılıp kapanırken yükseklik oynar; her adımda yeniden kurmak takılırdı.
    clearTimeout(bekle)
    bekle = setTimeout(boyutla, dokunmatik ? 250 : 60)
  })

  // --- Hız ayarı: kare aralığı uzarsa çözünürlük ya da ışın sayısı düşer ---
  // Kartın süresi tek başına yanıltıyor: boştayken saat hızını düşürdüğü için kolay kare de uzun
  // sürüyor. Çözünürlük bu yüzden ancak kareler gerçekten seyrekleşince iniyor, yer açılınca geri çıkıyor.
  const sureler = []
  let ortSure = 0
  const sureBas = () => { if (!zaman || sureler.length > 3) return null; const q = gl.createQuery(); gl.beginQuery(zaman.TIME_ELAPSED_EXT, q); return q }
  const sureBit = (q, tur) => { if (!q) return; gl.endQuery(zaman.TIME_ELAPSED_EXT); sureler.push([q, tur]) }
  let sonAyar = 0
  function sureOku(t) {
    while (sureler.length && gl.getQueryParameter(sureler[0][0], gl.QUERY_RESULT_AVAILABLE)) {
      const [q, tur] = sureler.shift(), ms = gl.getQueryParameter(q, gl.QUERY_RESULT) / 1e6
      gl.deleteQuery(q)
      if (!gl.getParameter(zaman.GPU_DISJOINT_EXT) && ms < 500) ayarla(ms, tur, t)
    }
  }
  let ara = 16, cikis = 0, yeniBoy = false
  function ayarla(ms, tur, t) {
    ortSure = ortSure ? ortSure * 0.9 + ms * 0.1 : ms
    if (tur !== ayarla.tur) { ayarla.tur = tur; ortSure = ms; sonAyar = t + 0.4; return }
    if (t - sonAyar < 0.35) return
    if (tur === 'D') {
      const p = domino.pay
      if (ortSure > 8.5 && p < 16) domino.pay = Math.min(16, Math.ceil(p * Math.min(2, ortSure / 7)))
      else if (ortSure < 4 && p > 1) domino.pay = Math.max(1, p - 1)
      else return
    } else if (ortSure > 10.5 && ara > 18.5 && dpr > 0.8) {
      dpr = Math.max(0.8, dpr * Math.max(0.7, Math.sqrt(8.5 / ortSure)))
      yeniBoy = true
    } else if (ortSure < 5 && dpr < tavan() && cikis < 4) {
      cikis++
      dpr = Math.min(tavan(), dpr * 1.2)
      yeniBoy = true
    } else return
    sonAyar = t
    ortSure = 0
  }

  // --- Fare ---
  const fare = new Vector2(), kay = new Vector2()
  let sonHareket = 0
  addEventListener('pointermove', (e) => { if (e.pointerType === 'mouse') { fare.set(e.clientX / innerWidth * 2 - 1, e.clientY / innerHeight * 2 - 1); sonHareket = performance.now() } }, { passive: true })
  let bas = null
  tuval.addEventListener('pointerdown', (e) => { bas = { x: e.clientX, y: e.clientY, son: e.clientX, id: e.pointerId }; if (s >= 5.2 && s < 7.4) { tuval.setPointerCapture(e.pointerId); tuval.style.cursor = 'grabbing' } })
  tuval.addEventListener('pointermove', (e) => {
    if (!bas || bas.id !== e.pointerId || s < 5.2 || s > 7.4) return
    domino.gunesCevir((e.clientX - bas.son) / innerWidth * -3.6)
    bas.son = e.clientX
    kirli = true
  })
  const birak = (e) => {
    tuval.style.cursor = ''
    if (bas && Math.hypot(e.clientX - bas.x, e.clientY - bas.y) < 8 && s > 1.95 && s < 3.05) at(e.clientX, e.clientY)
    bas = null
  }
  tuval.addEventListener('pointerup', birak)
  tuval.addEventListener('pointercancel', () => { bas = null; tuval.style.cursor = '' })

  function at(x, y) {
    if (!sarnic.orgu) return
    kamera.updateMatrixWorld()
    const o = kamera.position, d = new Vector3(x / innerWidth * 2 - 1, 1 - y / innerHeight * 2, 0.5).unproject(kamera).sub(o).normalize()
    // Işın tam gözden çıksaydı ucundan bakılır ve görünmezdi; çizgi biraz aşağıdan başlıyor.
    const sag = new Vector3(1, 0, 0).applyQuaternion(kamera.quaternion), ust = new Vector3(0, 1, 0).applyQuaternion(kamera.quaternion)
    const goz = o.clone().addScaledVector(sag, 0.10).addScaledVector(ust, -0.16)
    const { adlar } = sarnic.isinAt(o.toArray(), d.toArray(), saat, goz.toArray())
    const carpma = adlar.filter((a) => a !== 'gökyüzü').length
    const son = adlar.at(-1) === 'gökyüzü' ? 'Göğe ulaştı' : 'Sınıra geldi, bırakıldı'
    bul('#isin-sonuc').innerHTML = `${adlar.map((a) => `<span>${a}</span>`).join(' <em>→</em> ')}<br>${carpma === 0 ? 'Hiçbir şeye çarpmadı.' : `${carpma} çarpma. ${son}.`}`
    kirli = true
  }

  // --- Domino düğmesi ---
  const dugme = bul('#devir-dugme')
  let devirme = 0 // 1: devriliyor
  let elle = null
  dugme.addEventListener('click', () => {
    if (devirme || elle !== null) { devirme = 0; elle = null; dugme.textContent = 'Hepsini devir' } else { devirme = 1; elle = domino.cephe; dugme.textContent = 'Yeniden diz' }
    kirli = true
  })

  // --- Yükleme: önce ışınlar, sonra taşlar, sonra öteki sahneler ---
  const durum = bul('#durum')
  const yaz = (m) => { if (durum.textContent !== m) durum.textContent = m }
  let giris = 0, girisVar = false
  const yukle = async () => {
    const orguS = orguAl('sarnic')
    orguS.catch(() => {})
    const isin = await isinAl('sarnic-isin', (p) => yaz(`Işınlar yolda, %${Math.round(p * 100)}`))
    sarnic.isinKoy(isin, al('img/sarnic-320.webp', true))
    girisVar = true
    kirli = true
    sarnic.orguKoy(await orguS, r, kapiD)
    kirli = true
    yaz('Kaydırın, bir ışının peşinden gidelim')
    const orguK = await orguAl('kapadokya')
    kapadokya.orguKoy(orguK, r)
    kapadokya.agacKoy(await agacAl('kapadokya-agac'))
    kirli = true
    ;(globalThis.requestIdleCallback ?? setTimeout)(() => sarnic.agacKur())
  }
  yukle().catch((h) => { yalin(h); dur = true })

  // --- Yazılar ---
  const sekmeler = [...bul('#sekmeler').children], ornekYaz = bul('#ornek'), kutuSayi = bul('#kutu-sayi'), kutuYazi = bul('#kutu-yazi'), ust = bul('#bas')
  const metin = (el, m) => { if (el.textContent !== m) el.textContent = m }
  function yazilar(bilgi) {
    let g = 0
    for (const d of duraklar) {
      const x = (s - d.a) / (d.b - d.a)
      const ilk = d === duraklar[0], son = d === duraklar.at(-1)
      const o = Math.min(ilk ? 1 : gecis(0.05, 0.16, x), son ? 1 : 1 - gecis(0.84, 0.95, x)) * (x < 0 || (x > 1 && !son) ? 0 : 1)
      if (d.o !== o) { d.o = o; d.yazi.style.setProperty('--g', o.toFixed(3)); d.el.classList.toggle('acik', o > 0.5) }
      g = Math.max(g, o)
    }
    kok.style.setProperty('--g', g.toFixed(3))
    if (s >= 3 && s < 4) { const i = s < 3.3 ? 0 : s < 3.62 ? 1 : 2; sekmeler.forEach((e, k) => e.classList.toggle('simdi', k === i)) }
    if (s >= 5 && s < 6) metin(ornekYaz, String(Math.max(1, Math.round(domino.ornek))))
    if (bilgi && s >= 8 && s < 10) {
      const a = kapadokya.agacVeri
      if (s < 9.28) { metin(kutuSayi, sayi.format(2 ** bilgi.kat)); metin(kutuYazi, bilgi.kat ? `kutu, ağacın ${bilgi.kat}. katında` : 'kutu, her şey içinde') } else if (a) {
        const oran = kis(bilgi.adim / a.adimlar.length)
        metin(kutuSayi, sayi.format(Math.max(1, Math.round(oran * a.kutuTesti))))
        metin(kutuYazi, oran < 1 ? 'kutu denendi' : `kutu ve ${sayi.format(a.ucgenTesti)} üçgen denendi, ışın yerini buldu`)
      }
    }
  }

  // --- Döngü ---
  let s = 0, sonS = -1, saat = 0, once = performance.now(), sonCizim = 0, dur = false, gizli = false, etkindi = false
  document.addEventListener('visibilitychange', () => { gizli = document.hidden; once = performance.now() })
  boyutla()
  document.fonts?.ready.then(olc)
  new ResizeObserver(olc).observe(document.body)

  function kare(simdi) {
    if (dur) return
    requestAnimationFrame(kare)
    lenis?.raf(simdi)
    if (gizli) return
    // Hareket yokken 40, varken en çok 120 kare: 240 Hz ekranda kart boşuna ısınmasın.
    const y = scrollY
    s = dev?.s ?? konum(y)
    const etkin = s !== sonS || simdi - sonHareket < 600 || kirli || (girisVar && giris < 1) || devirme
    if (simdi - sonCizim < (etkin ? 1000 / 125 : 1000 / 42)) return
    const dt = Math.min(0.1, (simdi - once) / 1000)
    if (etkin && etkindi && dt < 0.1) {
      ara += (dt * 1000 - ara) * 0.06
      if (!zaman) ayarla(ara > 21 ? ara * 0.75 : 7, s >= 5 && s < 8 ? 'D' : 'S', simdi / 1000) // süre sayacı olmayan cihaz
    }
    etkindi = etkin
    once = simdi; sonCizim = simdi
    ust.classList.toggle('zeminde', y > zeminUst - 40)
    if (y > zeminUst + 2) { sonS = s; return } // tuval bütünüyle örtülü
    // Boy değişince tuval siliniyor: aynı karede yeniden çizilmezse bir an kara görünür.
    if (yeniBoy) { yeniBoy = false; boyutla() }
    ciz(dt, simdi / 1000)
    sonS = s
    kirli = false
  }

  function ciz(dt, t) {
    saat += dt
    if (girisVar && giris < 1) giris = SAKIN || s > 0.45 ? 1 : Math.min(1, giris + dt / 4.6)
    if (dev?.giris != null) giris = dev.giris
    const dar = kamera.aspect < 0.8
    let bilgi = null
    const q = sureBas()
    let tur = 'D'
    if (s < 5) {
      tur = 'S'
      sarnic.kamera(s, kamera, dar)
      oynat(dt, 1 - gecis(4.2, 4.7, s))
      sarnic.guncelle(s, saat, giris, ekran, ekran.y / (2 * Math.tan(kamera.fov * Math.PI / 360)))
      if (sarnic.nokta) sarnic.ciz(r, kamera)
      else { r.setRenderTarget(null); r.setClearColor(sarnic.u.uBosluk.value, 1); r.clear() }
    } else if (s < 8) {
      domino.kamera(s, kamera, dar)
      kamera.updateProjectionMatrix()
      // Önce 1, sonra 4, 16, 64, 256 örnek: kumun nasıl azaldığı kaydırmayla görünüyor.
      domino.enCok = s < 5.32 ? 1 : s < 5.46 ? 4 : s < 5.6 ? 16 : s < 5.74 ? 64 : 256
      if (devirme) { elle += dt * 34; if (elle >= domino.taslar.length - 1) { elle = domino.taslar.length - 1; devirme = 0 } }
      domino.devir(elle ?? 78 + 118 * gecis(6.02, 7.35, s))
      domino.ciz(kamera, s)
    } else {
      tur = 'K'
      kapadokya.kamera(s, kamera, dar)
      oynat(dt, gecis(8.2, 8.6, s))
      bilgi = kapadokya.guncelle(s, saat, ekran)
      kapadokya.ciz(r, kamera)
    }
    sureBit(q, tur)
    sureOku(t)
    yazilar(bilgi)
  }

  /** Farenin kamerayı hafifçe oynatması; kapılardan geçerken kapanıyor ki görüntüler çakışsın. */
  function oynat(dt, pay) {
    kay.x = yaklas(kay.x, fare.x, 3, dt); kay.y = yaklas(kay.y, fare.y, 3, dt)
    const k = SAKIN || dokunmatik ? 0 : pay
    const bak = kamera.userData.bak, u = kamera.position.distanceTo(bak)
    const sag = new Vector3(1, 0, 0).applyQuaternion(kamera.quaternion)
    kamera.position.addScaledVector(sag, kay.x * 0.022 * u * k)
    kamera.position.y = Math.max(0.35, kamera.position.y - kay.y * 0.014 * u * k)
    kamera.lookAt(bak)
    kamera.updateProjectionMatrix()
  }

  // Geliştirirken sahneyi elle gezmek ve kare kaydetmek için.
  const dev = import.meta.env.DEV ? (window.__ = { s: null, giris: null }) : null
  if (dev) {
    Object.assign(dev, {
      sarnic, domino, kapadokya, kamera, r, kalite, git: (x) => { dev.s = x; kirli = true },
      sure: () => ortSure, dpr: () => dpr, ara: () => ara,
      /** s0'dan s1'e n kare: her karenin işlemci + ekran kartı süresi (ms), bitmesi beklenerek. */
      olc(s0, s1, n = 60) {
        const T = [], C = [], p = new Uint8Array(4)
        for (let i = 0; i < n; i++) {
          s = dev.s = s0 + (s1 - s0) * i / (n - 1)
          const t = performance.now(); ciz(1 / 60, t / 1000); C.push(performance.now() - t)
          gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, p); T.push(performance.now() - t)
        }
        dev.s = null
        const y = (D, k) => +D.slice(4).sort((a, b) => a - b)[Math.floor((n - 4) * k)].toFixed(1)
        return { s: `${s0}-${s1}`, p50: y(T, 0.5), p95: y(T, 0.95), enCok: y(T, 0.999), cpu: y(C, 0.5), dpr: +dpr.toFixed(2), pay: domino.pay }
      },
      async cek(ad, x, { n = 1, giris: g = 1, en = 1600 } = {}) {
        dev.s = x; dev.giris = g; s = x
        for (let i = 0; i < n; i++) ciz(1 / 60, performance.now() / 1000)
        const c = document.createElement('canvas'); c.width = en; c.height = Math.round(en * tuval.height / tuval.width)
        c.getContext('2d').drawImage(tuval, 0, 0, c.width, c.height)
        const b = await new Promise((k) => c.toBlob(k, 'image/jpeg', 0.9))
        await fetch(`/__cekim?ad=${ad}`, { method: 'POST', body: b })
        return b.size
      },
    })
  }
  requestAnimationFrame(kare)
}
