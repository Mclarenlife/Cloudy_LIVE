import { test } from 'node:test'
import assert from 'node:assert/strict'
import { once } from 'node:events'
import { WebSocket } from 'ws'
import { createLiveServer } from '../server.js'
import { existsSync } from 'node:fs'

async function setup(t) {
  const server = createLiveServer()
  server.listen(0, '127.0.0.1')
  await once(server, 'listening')
  const host = '127.0.0.1:' + server.address().port
  const origin = 'http://' + host
  const sockets = []
  t.after(() => {
    for (const client of sockets) client.terminate()
    server.close()
  })
  const connect = (path) => {
    const ws = new WebSocket('ws://' + host + path, { origin })
    sockets.push(ws)
    return ws
  }
  return { origin, connect }
}
function message(ws, type) {
  return new Promise((resolve, reject) => {
    const timeout = setTimeout(() => reject(Error('missing ' + type)), 2000)
    function handle(data) {
      const msg = JSON.parse(data)
      if (msg.type === type) {
        clearTimeout(timeout)
        ws.off('message', handle)
        resolve(msg)
      }
    }
    ws.on('message', handle)
  })
}
test('Cloudy only accepts local non-browser posts and validates frequency bands', async (t) => {
  const { origin, connect } = await setup(t)
  const ws = connect('/feed')
  await once(ws, 'open')
  const frame = {
    id: 't',
    title: 'test',
    time: 1,
    duration: 3,
    bpm: 110,
    playing: true,
    members: [],
    bands: [0.5, 0.2, 0.1, 0],
  }
  const post = (body, headers = {}) =>
    fetch(origin + '/cloudy', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json', ...headers },
      body: JSON.stringify(body),
    })
  assert.equal((await post(frame, { Origin: 'http://example.org' })).status, 403)
  assert.equal((await post({ ...frame, bands: [1, 2, 3, 4] })).status, 400)
  const received = message(ws, undefined)
  assert.equal((await post(frame)).status, 204)
  assert.deepEqual(await received, frame)
})
test('rooms distribute playback to guests and promote the remaining member', async (t) => {
  const { connect } = await setup(t)
  const path = '/room/0123456789abcdef'
  const host = connect(path)
  const list = await message(host, 'members')
  const guest = connect(path)
  const joined = await message(guest, 'members')
  assert.equal(joined.members.length, 2)
  assert.equal(joined.members[0].id, list.members[0].id)
  const sync = message(guest, 'sync')
  host.send(JSON.stringify({ type: 'sync', song: 'demo', time: 14, playing: true }))
  assert.equal((await sync).time, 14)
  const promotion = message(guest, 'members')
  host.close()
  assert.equal((await promotion).members[0].id, joined.members[1].id)
})
test(
  'the player can seek in the built-in audio file',
  { skip: !existsSync('dist/afterglow.mp3') },
  async (t) => {
    const { origin } = await setup(t)
    const response = await fetch(origin + '/afterglow.mp3', { headers: { Range: 'bytes=50000-59999' } })
    assert.equal(response.status, 206)
    assert.equal((await response.arrayBuffer()).byteLength, 10000)
    assert.match(response.headers.get('content-range'), /^bytes 50000-59999\//)
  },
)
