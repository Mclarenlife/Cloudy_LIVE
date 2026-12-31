import { createServer } from 'node:http'
import { spawn } from 'node:child_process'
import { randomUUID } from 'node:crypto'
import { readFile } from 'node:fs/promises'
import { fileURLToPath } from 'node:url'
import { WebSocketServer, WebSocket } from 'ws'

const colors = ['#ff86bb', '#9b89ff', '#43d6ef', '#ffa454', '#8ce1a7']
const local = ['127.0.0.1', '::1', '::ffff:127.0.0.1']
const types = {
  js: 'text/javascript',
  css: 'text/css',
  html: 'text/html',
  svg: 'image/svg+xml',
  mp3: 'audio/mpeg',
}
const validTime = (n) => Number.isFinite(n) && n >= 0 && n < 1e7
export function validFrame(f) {
  return (
    f &&
    typeof f.title === 'string' &&
    typeof f.id === 'string' &&
    typeof f.playing === 'boolean' &&
    validTime(f.time) &&
    validTime(f.duration) &&
    validTime(f.bpm) &&
    Array.isArray(f.bands) &&
    f.bands.length > 3 &&
    f.bands.length <= 256 &&
    f.bands.every((n) => Number.isFinite(n) && n >= 0 && n <= 1) &&
    Array.isArray(f.members) &&
    f.members.length <= 16 &&
    f.members.every((m) => typeof m?.name === 'string' && typeof m.id === 'string')
  )
}
export function createLiveServer(lan = false) {
  const rooms = new Map(),
    feed = new Set()
  let latest = null,
    received = 0
  function sameHost(req) {
    return lan || /^(localhost|127\.0\.0\.1)(:\d+)?$/.test(req.headers.host || '')
  }
  function localAccess(req) {
    return (
      local.includes(req.socket.remoteAddress) &&
      /^(localhost|127\.0\.0\.1)(:\d+)?$/.test(req.headers.host || '')
    )
  }
  const server = createServer(async (req, res) => {
    function fail(status) {
      res.writeHead(status).end()
    }
    if (!sameHost(req)) return fail(403)
    const path = req.url.split('?')[0]
    if (path === '/cloudy') {
      if (
        !localAccess(req) ||
        req.headers.origin ||
        req.method !== 'POST' ||
        req.headers['content-type'] !== 'application/json'
      )
        return fail(403)
      try {
        let data = ''
        for await (const chunk of req.setEncoding('utf8')) {
          data += chunk
          if (data.length > 32768) return fail(413)
        }
        const f = JSON.parse(data)
        if (!validFrame(f)) return fail(400)
        latest = JSON.stringify(f)
        received = Date.now()
        for (const ws of feed)
          if (ws.readyState === WebSocket.OPEN && ws.bufferedAmount < 65536) ws.send(latest)
        return fail(204)
      } catch {
        return fail(400)
      }
    }
    if (!/^\/(?:assets\/)?[a-zA-Z0-9_.-]*$/.test(path) || path.includes('..')) return fail(404)
    const file = path === '/' ? '/index.html' : path
    const type = types[file.split('.').pop()]
    if (!type) return fail(404)
    try {
      const data = await readFile(new URL('./dist' + file, import.meta.url))
      const headers = {
        'Content-Type': type,
        'X-Content-Type-Options': 'nosniff',
        'Content-Length': data.length,
        'Accept-Ranges': 'bytes',
      }
      if (req.headers.range) {
        const match = /^bytes=(\d+)-(\d*)$/.exec(req.headers.range)
        const start = Number(match?.[1])
        const end = Math.min(Number(match?.[2] || data.length - 1), data.length - 1)
        if (!match || start > end || start >= data.length)
          return res.writeHead(416, { 'Content-Range': 'bytes */' + data.length }).end()
        res.writeHead(206, {
          ...headers,
          'Content-Length': end - start + 1,
          'Content-Range': 'bytes ' + start + '-' + end + '/' + data.length,
        })
        return res.end(data.subarray(start, end + 1))
      }
      res.writeHead(200, headers)
      res.end(data)
    } catch {
      fail(404)
    }
  })
  const sockets = new WebSocketServer({ noServer: true, maxPayload: 4096 })
  server.on('upgrade', (req, socket, head) => {
    const path = req.url
    if (
      !sameHost(req) ||
      req.headers.origin !== 'http://' + req.headers.host ||
      !((path === '/feed' && localAccess(req)) || /^\/room\/[a-f0-9]{16}$/.test(path))
    )
      return socket.destroy()
    sockets.handleUpgrade(req, socket, head, (ws) => {
      if (path === '/feed') {
        feed.add(ws)
        if (Date.now() - received < 1500) ws.send(latest)
        ws.on('close', () => feed.delete(ws))
        ws.on('error', () => ws.terminate())
        return
      }
      const room = rooms.get(path) || new Map()
      if (room.size >= 12 || (rooms.size >= 100 && !rooms.has(path))) return ws.close(1013)
      rooms.set(path, room)
      const member = {
        id: randomUUID(),
        name: '听众 ' + (room.size + 1),
        color: colors[room.size % colors.length],
      }
      room.set(ws, member)
      const send = (msg, except) => {
        for (const client of room.keys())
          if (client !== except && client.readyState === WebSocket.OPEN && client.bufferedAmount < 65536)
            client.send(JSON.stringify(msg))
      }
      const roster = () => send({ type: 'members', members: [...room.values()] })
      ws.send(JSON.stringify({ type: 'you', id: member.id }))
      roster()
      ws.on('message', (data) => {
        try {
          const msg = JSON.parse(data)
          if (msg.type === 'name' && typeof msg.name === 'string') {
            member.name = msg.name.trim().slice(0, 16) || member.name
            roster()
          }
          if (
            msg.type === 'sync' &&
            room.keys().next().value === ws &&
            typeof msg.song === 'string' &&
            validTime(msg.time)
          ) {
            send(
              { type: 'sync', song: msg.song.slice(0, 320), time: msg.time, playing: !!msg.playing },
              ws,
            )
          }
        } catch {
          ws.close(1007)
        }
      })
      ws.on('error', () => ws.terminate())
      ws.on('close', () => {
        room.delete(ws)
        if (!room.size) rooms.delete(path)
        else roster()
      })
    })
  })
  return server
}
if (process.argv[1] === fileURLToPath(import.meta.url)) {
  const lan = process.argv.includes('--lan')
  const port = Number(process.env.PORT) || 4177
  createLiveServer(lan).listen(port, lan ? '0.0.0.0' : '127.0.0.1', () => {
    const url = 'http://127.0.0.1:' + port
    console.log('Cloudy LIVE  ' + url + (lan ? '  (LAN enabled)' : ''))
    if (process.platform === 'win32' && process.argv.includes('--open')) {
      spawn('rundll32.exe', ['url.dll,FileProtocolHandler', url], {
        windowsHide: true,
        stdio: 'ignore',
      }).unref()
    }
  })
}
