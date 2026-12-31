// Bundle all assets in one file, usable even from a file:// URL.
import { readFileSync, writeFileSync } from 'node:fs'
const read = (path) => readFileSync('dist' + path, 'utf8')
const data = (path, mime) => 'data:' + mime + ';base64,' + readFileSync('dist' + path).toString('base64')
const html = read('/index.html')
  .replace(
    /<link rel="stylesheet"[^>]+href="([^"]+)"[^>]*>/,
    (_, css) => '<style>' + read(css) + '</style>',
  )
  .replace(/<script type="module"[^>]+src="([^"]+)"[^>]*><\/script>/, (_, js) => {
    const code = read(js).replaceAll('/afterglow.mp3', data('/afterglow.mp3', 'audio/mpeg'))
    return (
      '<script type="module" src="data:text/javascript;base64,' +
      Buffer.from(code).toString('base64') +
      '"></script>'
    )
  })
  .replaceAll('/cloud.svg', data('/cloud.svg', 'image/svg+xml'))
  .replaceAll('/cover.svg', data('/cover.svg', 'image/svg+xml'))
if (html.length < 1_000_000 || html.includes('"/assets/')) throw Error('Portable build incomplete')
const notices = ['three', 'lucide']
  .map((pkg) => readFileSync('node_modules/' + pkg + '/LICENSE', 'utf8'))
  .join('\n\n')
const withNotices = (markup) => markup + '\n<!--\n' + notices + '\n-->\n'
writeFileSync('dist/index.html', withNotices(read('/index.html')))
writeFileSync('dist/Cloudy-LIVE.html', withNotices(html))
