import fs from 'node:fs'
import path from 'node:path'
import { defineConfig } from 'vite'

// Yalnızca geliştirirken: sayfa kendi karesini dosyaya yazabilsin, resimler tam boyda denetlenebilsin.
const cekim = {
  name: 'cekim', apply: 'serve',
  configureServer(s) {
    s.middlewares.use('/__cekim', (req, res) => {
      const ad = new URL(req.url, 'http://x').searchParams.get('ad')?.replace(/[^\w-]/g, '') || 'kare'
      const klasor = path.resolve('.cekim')
      fs.mkdirSync(klasor, { recursive: true })
      const parca = []
      req.on('data', (c) => parca.push(c)).on('end', () => { fs.writeFileSync(path.join(klasor, `${ad}.jpg`), Buffer.concat(parca)); res.end('ok') })
    })
  },
}

export default defineConfig({
  base: './',
  plugins: [cekim],
  server: { port: 5220, strictPort: true },
  build: { outDir: '../site', emptyOutDir: true, target: 'es2022', chunkSizeWarningLimit: 1200, assetsInlineLimit: 0 },
})
