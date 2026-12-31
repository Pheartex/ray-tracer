// Geliştirme sunucusu; hangi klasörden çağrılırsa çağrılsın çalışır.
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { createServer } from 'vite'

const kok = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..')
process.chdir(kok)
const s = await createServer({ root: kok })
await s.listen()
s.printUrls()
