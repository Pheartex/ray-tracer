// site/ klasörünü yalnızca bu bilgisayarda sunar ve tarayıcıyı açar. Bağımlılığı yok.
import { spawn } from 'node:child_process'
import { createReadStream, existsSync, statSync } from 'node:fs'
import { createServer } from 'node:http'
import { extname, join, normalize, sep } from 'node:path'
import { fileURLToPath } from 'node:url'

const kok = join(fileURLToPath(new URL('../..', import.meta.url)), 'site')
const TUR = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8', '.css': 'text/css; charset=utf-8', '.svg': 'image/svg+xml', '.webp': 'image/webp', '.png': 'image/png', '.woff2': 'font/woff2' }

const sunucu = createServer((istek, yanit) => {
  let yol
  try { yol = normalize(decodeURIComponent(new URL(istek.url, 'http://x').pathname)) } catch { yanit.writeHead(400).end(); return }
  let dosya = join(kok, yol)
  if (dosya !== kok && !dosya.startsWith(kok + sep)) { yanit.writeHead(403).end(); return }
  if (existsSync(dosya) && statSync(dosya).isDirectory()) dosya = join(dosya, 'index.html')
  if (!existsSync(dosya)) { yanit.writeHead(404).end('404'); return }
  yanit.writeHead(200, { 'content-type': TUR[extname(dosya)] ?? 'application/octet-stream', 'content-length': statSync(dosya).size, 'cache-control': 'no-cache' })
  if (istek.method === 'HEAD') yanit.end(); else createReadStream(dosya).pipe(yanit)
})
let kapi = Number(process.env.PORT) || 5327
sunucu.on('error', (h) => { if (h.code === 'EADDRINUSE' && kapi < 5345) sunucu.listen(++kapi, '127.0.0.1'); else throw h })
sunucu.on('listening', () => {
  const adres = `http://localhost:${kapi}/`
  console.log(`\n  Isin izleyici  ${adres}\n\n  Kapatmak icin bu pencereyi kapat.\n`)
  if (process.argv.includes('--acma')) return
  const [k, a] = process.platform === 'win32' ? ['cmd', ['/c', 'start', '', adres]] : process.platform === 'darwin' ? ['open', [adres]] : ['xdg-open', [adres]]
  spawn(k, a, { stdio: 'ignore', detached: true }).unref()
})
sunucu.listen(kapi, '127.0.0.1')
